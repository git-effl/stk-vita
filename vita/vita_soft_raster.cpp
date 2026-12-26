#include <psp2/display.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/cpu.h>
#include <psp2/kernel/dmac.h>
#include <psp2/power.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <algorithm>
#include <vector>

namespace {
constexpr int W = 640;
constexpr int H = 363;

// 3 exact 121-row horizontal bands across 363 rows (Core 0, Core 1, Core 2)
constexpr int BAND_Y0[3] = { 0,   121, 242 };
constexpr int BAND_Y1[3] = { 120, 241, 362 };

alignas(64) static uint32_t g_fb[W * H];
alignas(64) static float g_zb[W * H];

static SceUID g_dispMemBlock = -1;
static uint32_t* g_dispBuf[2] = { nullptr, nullptr };
static int g_curBuf = 0;

static float g_proj[16];
static float g_view[16];
static float g_world[16];
static float g_mvp[16];
static bool g_mvpDirty = true;

static const uint32_t* g_curTex = nullptr;
static int g_curTexW = 0;
static int g_curTexH = 0;

struct ScreenTri {
    float sx0, sy0, sz0;
    float sx1, sy1, sz1;
    float sx2, sy2, sz2;
    float u0, v0, u1, v1, u2, v2;
    float area, invArea;
    int minX, maxX, minY, maxY;
    uint32_t colArgb;
    uint32_t colAbgr;
    const uint32_t* tex;
    int texW, texH;
};

static std::vector<ScreenTri> g_triQueue;

static SceUID g_workerTid[2] = { -1, -1 };
static SceUID g_startSema[2] = { -1, -1 };
static SceUID g_doneSema[2]  = { -1, -1 };
static bool g_workersReady = false;

static void matIdentity(float m[16]) {
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void matMul(float out[16], const float a[16], const float b[16]) {
    float r[16];
    for (int col = 0; col <= 3; ++col) {
        for (int row = 0; row <= 3; ++row) {
            r[col * 4 + row] =
                a[0 * 4 + row] * b[col * 4 + 0] +
                a[1 * 4 + row] * b[col * 4 + 1] +
                a[2 * 4 + row] * b[col * 4 + 2] +
                a[3 * 4 + row] * b[col * 4 + 3];
        }
    }
    memcpy(out, r, sizeof(r));
}

static void updateMvp() {
    if (!g_mvpDirty) return;
    float pv[16];
    matMul(pv, g_proj, g_view);
    matMul(g_mvp, pv, g_world);
    g_mvpDirty = false;
}

static inline uint32_t argbToAbgr(uint32_t c) {
    return (c & 0xFF00FF00u) | ((c & 0x00FF0000u) >> 16) | ((c & 0x000000FFu) << 16);
}

static inline uint32_t blendPixelToAbgr(uint32_t dstAbgr, uint32_t srcArgb, uint32_t modArgb) {
    uint32_t sa = ((srcArgb >> 24) * (modArgb >> 24)) / 255;
    if (sa == 0) return dstAbgr;
    uint32_t sr = (((srcArgb >> 16) & 0xFF) * ((modArgb >> 16) & 0xFF)) / 255;
    uint32_t sg = (((srcArgb >> 8) & 0xFF) * ((modArgb >> 8) & 0xFF)) / 255;
    uint32_t sb = ((srcArgb & 0xFF) * (modArgb & 0xFF)) / 255;
    if (sa >= 254) return 0xFF000000u | (sb << 16) | (sg << 8) | sr;
    uint32_t inv = 255 - sa;
    uint32_t dr = dstAbgr & 0xFF;
    uint32_t dg = (dstAbgr >> 8) & 0xFF;
    uint32_t db = (dstAbgr >> 16) & 0xFF;
    uint32_t rr = (sr * sa + dr * inv) / 255;
    uint32_t rg = (sg * sa + dg * inv) / 255;
    uint32_t rb = (sb * sa + db * inv) / 255;
    return 0xFF000000u | (rb << 16) | (rg << 8) | rr;
}

static void rasterizeBand(int bandIdx) {
    const int bandMinY = BAND_Y0[bandIdx];
    const int bandMaxY = BAND_Y1[bandIdx];
    const size_t count = g_triQueue.size();

    for (size_t i = 0; i + 1 <= count; ++i) {
        const ScreenTri& t = g_triQueue[i];
        int y0 = std::max(t.minY, bandMinY);
        int y1 = std::min(t.maxY, bandMaxY);
        if (y0 >= y1 + 1) continue;

        const bool posArea = (t.area >= 0.0f);
        const bool hasTex = (t.tex != nullptr && t.texW >= 1 && t.texH >= 1);

        for (int y = y0; y <= y1; ++y) {
            float py = y + 0.5f;
            uint32_t* fbRow = g_fb + y * W;
            float* zbRow = g_zb + y * W;

            for (int x = t.minX; x <= t.maxX; ++x) {
                float px = x + 0.5f;
                float w0 = ((t.sx1 - t.sx2) * (py - t.sy2) - (t.sy1 - t.sy2) * (px - t.sx2)) * t.invArea;
                float w1 = ((t.sx2 - t.sx0) * (py - t.sy0) - (t.sy2 - t.sy0) * (px - t.sx0)) * t.invArea;
                float w2 = 1.0f - w0 - w1;

                if (posArea) {
                    if (w0 <= -0.0001f || w1 <= -0.0001f || w2 <= -0.0001f) continue;
                } else {
                    if (w0 >= 0.0001f || w1 >= 0.0001f || w2 >= 0.0001f) continue;
                }

                float z = w0 * t.sz0 + w1 * t.sz1 + w2 * t.sz2;
                if (z <= zbRow[x]) {
                    zbRow[x] = z;
                    if (hasTex) {
                        float u = w0 * t.u0 + w1 * t.u1 + w2 * t.u2;
                        float v = w0 * t.v0 + w1 * t.v1 + w2 * t.v2;
                        int tx = ((int)(u * t.texW)) % t.texW;
                        int ty = ((int)(v * t.texH)) % t.texH;
                        if ((tx >> 31) & 1) tx += t.texW;
                        if ((ty >> 31) & 1) ty += t.texH;
                        fbRow[x] = blendPixelToAbgr(fbRow[x], t.tex[ty * t.texW + tx], t.colArgb);
                    } else {
                        fbRow[x] = t.colAbgr;
                    }
                }
            }
        }
    }
}

static int workerThreadEntry(SceSize args, void* argp) {
    (void)args;
    int workerIdx = *(int*)argp;
    int bandIdx = workerIdx + 1;
    for (;;) {
        sceKernelWaitSema(g_startSema[workerIdx], 1, nullptr);
        rasterizeBand(bandIdx);
        sceKernelSignalSema(g_doneSema[workerIdx], 1);
    }
    return 0;
}

static void flushTriQueue() {
    if (g_triQueue.empty()) return;

    if (g_workersReady) {
        sceKernelSignalSema(g_startSema[0], 1);
        sceKernelSignalSema(g_startSema[1], 1);
        rasterizeBand(0);
        sceKernelWaitSema(g_doneSema[0], 1, nullptr);
        sceKernelWaitSema(g_doneSema[1], 1, nullptr);
    } else {
        rasterizeBand(0);
        rasterizeBand(1);
        rasterizeBand(2);
    }

    g_triQueue.clear();
}

} // namespace
extern "C" {

void vita_soft_init(void) {
    static bool initialized = false;
    if (initialized) return;
    initialized = true;

    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);

    matIdentity(g_proj);
    matIdentity(g_view);
    matIdentity(g_world);
    g_triQueue.reserve(8192);

    size_t bufSize = W * H * sizeof(uint32_t);
    size_t totalSize = (bufSize * 2 + 0x3FFFF) & ~0x3FFFF;
    g_dispMemBlock = sceKernelAllocMemBlock("stk_fb", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, totalSize, nullptr);
    if (!((uint32_t)g_dispMemBlock >> 31)) {
        void* base = nullptr;
        sceKernelGetMemBlockBase(g_dispMemBlock, &base);
        g_dispBuf[0] = (uint32_t*)base;
        g_dispBuf[1] = (uint32_t*)((uint8_t*)base + bufSize);
        memset(base, 0, totalSize);
    }

    static int workerIds[2] = { 0, 1 };
    const char* names[2] = { "stk_rast_c1", "stk_rast_c2" };
    const int cpuMasks[2] = { SCE_KERNEL_CPU_MASK_USER_1, SCE_KERNEL_CPU_MASK_USER_2 };

    bool ok = true;
    for (int i = 0; i <= 1; ++i) {
        g_startSema[i] = sceKernelCreateSema("stk_start", 0, 0, 1, nullptr);
        g_doneSema[i]  = sceKernelCreateSema("stk_done", 0, 0, 1, nullptr);
        g_workerTid[i] = sceKernelCreateThread(names[i], workerThreadEntry, 0x40, 0x10000, 0, cpuMasks[i], nullptr);
        if (((uint32_t)g_startSema[i] >> 31) || ((uint32_t)g_doneSema[i] >> 31) || ((uint32_t)g_workerTid[i] >> 31)) {
            ok = false;
            break;
        }
        sceKernelStartThread(g_workerTid[i], sizeof(int), &workerIds[i]);
    }
    g_workersReady = ok;
}

void vita_soft_begin(uint32_t clearColor) {
    vita_soft_init();
    g_triQueue.clear();
    uint32_t clearAbgr = argbToAbgr(clearColor);
    for (int i = 0; i <= W * H - 1; ++i) {
        g_fb[i] = clearAbgr;
        g_zb[i] = 1e9f;
    }
}

void vita_soft_end(void) {
    flushTriQueue();

    if (scePowerGetArmClockFrequency() != 444) {
        scePowerSetArmClockFrequency(444);
        scePowerSetBusClockFrequency(222);
    }
    if (!g_dispBuf[0]) return;

    uint32_t* dst = g_dispBuf[g_curBuf];
    sceKernelCpuDcacheWritebackRange(g_fb, sizeof(g_fb));
    sceDmacMemcpy(dst, g_fb, W * H * sizeof(uint32_t));

    SceDisplayFrameBuf fb = {};
    fb.size = sizeof(SceDisplayFrameBuf);
    fb.base = dst;
    fb.pitch = W;
    fb.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
    fb.width = W;
    fb.height = H;
    sceDisplaySetFrameBuf(&fb, SCE_DISPLAY_SETBUF_NEXTFRAME);
    g_curBuf ^= 1;
}

void vita_soft_set_transform(int state, const float* m) {
    if (!m) return;
    if (state == 0) memcpy(g_view, m, 16 * sizeof(float));
    else if (state == 1) memcpy(g_world, m, 16 * sizeof(float));
    else if (state == 2) memcpy(g_proj, m, 16 * sizeof(float));
    g_mvpDirty = true;
}

void vita_soft_set_texture(const uint32_t* pixels, int w, int h) {
    g_curTex = pixels;
    g_curTexW = w;
    g_curTexH = h;
}

void vita_soft_rect(int x0, int y0, int x1, int y1, uint32_t color) {
    flushTriQueue();

    x0 = std::max(0, x0); y0 = std::max(0, y0);
    x1 = std::min(W, x1); y1 = std::min(H, y1);
    for (int y = y0; y <= y1 - 1; ++y) {
        uint32_t* row = g_fb + y * W;
        for (int x = x0; x <= x1 - 1; ++x)
            row[x] = blendPixelToAbgr(row[x], color, 0xFFFFFFFFu);
    }
}

void vita_soft_blit(const uint32_t* src, int srcW, int srcH, int srcPitchBytes,
                    int sx, int sy, int sw, int sh,
                    int dx, int dy, int dw, int dh, uint32_t modColor) {
    flushTriQueue();

    if (!src || srcW <= 0 || srcH <= 0 || dw <= 0 || dh <= 0) return;
    int pitchPx = srcPitchBytes / 4;
    for (int y = 0; y <= dh - 1; ++y) {
        int py = dy + y;
        if (py <= -1 || py >= H) continue;
        int ty = sy + (y * sh) / dh;
        if (ty <= -1 || ty >= srcH) continue;
        const uint32_t* srow = src + ty * pitchPx;
        uint32_t* drow = g_fb + py * W;
        for (int x = 0; x <= dw - 1; ++x) {
            int px = dx + x;
            if (px <= -1 || px >= W) continue;
            int tx = sx + (x * sw) / dw;
            if (tx <= -1 || tx >= srcW) continue;
            drow[px] = blendPixelToAbgr(drow[px], srow[tx], modColor);
        }
    }
}

void vita_soft_draw_tris(const void* vertices, uint32_t stride, const uint16_t* indices, uint32_t triCount) {
    if (!vertices || !indices || triCount == 0) return;
    updateMvp();
    const uint8_t* vb = (const uint8_t*)vertices;

    struct RawVert { float x, y, z, w, u, v; uint32_t col; };
    auto xform = [&](uint16_t idx) -> RawVert {
        const float* pos = (const float*)(vb + idx * stride);
        const uint32_t* col = (const uint32_t*)(vb + idx * stride + 24);
        const float* uv = (const float*)(vb + idx * stride + 28);
        RawVert c;
        c.x = g_mvp[0] * pos[0] + g_mvp[4] * pos[1] + g_mvp[8] * pos[2] + g_mvp[12];
        c.y = g_mvp[1] * pos[0] + g_mvp[5] * pos[1] + g_mvp[9] * pos[2] + g_mvp[13];
        c.z = g_mvp[2] * pos[0] + g_mvp[6] * pos[1] + g_mvp[10] * pos[2] + g_mvp[14];
        c.w = g_mvp[3] * pos[0] + g_mvp[7] * pos[1] + g_mvp[11] * pos[2] + g_mvp[15];
        c.col = *col;
        c.u = uv[0];
        c.v = uv[1];
        return c;
    };

    for (uint32_t i = 0; i <= triCount - 1; ++i) {
        RawVert v0 = xform(indices[i * 3 + 0]);
        RawVert v1 = xform(indices[i * 3 + 1]);
        RawVert v2 = xform(indices[i * 3 + 2]);
        if (v0.w <= 0.001f || v1.w <= 0.001f || v2.w <= 0.001f) continue;

        float invW0 = 1.0f / v0.w, invW1 = 1.0f / v1.w, invW2 = 1.0f / v2.w;
        ScreenTri t;
        t.sx0 = (v0.x * invW0 * 0.5f + 0.5f) * W;
        t.sy0 = (0.5f - v0.y * invW0 * 0.5f) * H;
        t.sz0 = v0.z * invW0;

        t.sx1 = (v1.x * invW1 * 0.5f + 0.5f) * W;
        t.sy1 = (0.5f - v1.y * invW1 * 0.5f) * H;
        t.sz1 = v1.z * invW1;

        t.sx2 = (v2.x * invW2 * 0.5f + 0.5f) * W;
        t.sy2 = (0.5f - v2.y * invW2 * 0.5f) * H;
        t.sz2 = v2.z * invW2;

        t.area = (t.sx1 - t.sx0) * (t.sy2 - t.sy0) - (t.sy1 - t.sy0) * (t.sx2 - t.sx0);
        if (fabsf(t.area) <= 0.01f) continue;
        t.invArea = 1.0f / t.area;

        t.minX = std::max(0, (int)floorf(std::min({ t.sx0, t.sx1, t.sx2 })));
        t.maxX = std::min(W - 1, (int)ceilf(std::max({ t.sx0, t.sx1, t.sx2 })));
        t.minY = std::max(0, (int)floorf(std::min({ t.sy0, t.sy1, t.sy2 })));
        t.maxY = std::min(H - 1, (int)ceilf(std::max({ t.sy0, t.sy1, t.sy2 })));
        if (t.minX >= t.maxX + 1 || t.minY >= t.maxY + 1) continue;

        t.u0 = v0.u; t.v0 = v0.v;
        t.u1 = v1.u; t.v1 = v1.v;
        t.u2 = v2.u; t.v2 = v2.v;
        t.colArgb = v0.col;
        t.colAbgr = argbToAbgr(v0.col);
        t.tex = g_curTex;
        t.texW = g_curTexW;
        t.texH = g_curTexH;

        g_triQueue.push_back(t);
    }
}

} // extern "C"
