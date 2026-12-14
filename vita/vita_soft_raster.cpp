#include "SDL2/SDL.h"
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <algorithm>

namespace {
constexpr int W = 960;
constexpr int H = 544;

static uint32_t g_fb[W * H];
static float g_zb[W * H];
static SDL_Window* g_win = nullptr;
static SDL_Renderer* g_ren = nullptr;
static SDL_Texture* g_tex = nullptr;

static float g_proj[16];
static float g_view[16];
static float g_world[16];
static float g_mvp[16];
static bool g_mvpDirty = true;

static const uint32_t* g_curTex = nullptr;
static int g_curTexW = 0;
static int g_curTexH = 0;

static void matIdentity(float m[16]) {
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void matMul(float out[16], const float a[16], const float b[16]) {
    float r[16];
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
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

static inline uint32_t blendPixel(uint32_t dst, uint32_t src, uint32_t modColor) {
    uint32_t sa = ((src >> 24) * (modColor >> 24)) / 255;
    if (sa == 0) return dst;
    uint32_t sr = (((src >> 16) & 0xFF) * ((modColor >> 16) & 0xFF)) / 255;
    uint32_t sg = (((src >> 8) & 0xFF) * ((modColor >> 8) & 0xFF)) / 255;
    uint32_t sb = ((src & 0xFF) * (modColor & 0xFF)) / 255;
    if (sa >= 254) return 0xFF000000u | (sr << 16) | (sg << 8) | sb;
    uint32_t inv = 255 - sa;
    uint32_t dr = (dst >> 16) & 0xFF;
    uint32_t dg = (dst >> 8) & 0xFF;
    uint32_t db = dst & 0xFF;
    uint32_t rr = (sr * sa + dr * inv) / 255;
    uint32_t rg = (sg * sa + dg * inv) / 255;
    uint32_t rb = (sb * sa + db * inv) / 255;
    return 0xFF000000u | (rr << 16) | (rg << 8) | rb;
}

struct ClipVert {
    float x, y, z, w;
    float u, v;
    uint32_t col;
};
static void drawTriangle(const ClipVert& v0, const ClipVert& v1, const ClipVert& v2) {
    if (v0.w <= 0.001f || v1.w <= 0.001f || v2.w <= 0.001f) return;

    float invW0 = 1.0f / v0.w, invW1 = 1.0f / v1.w, invW2 = 1.0f / v2.w;
    float sx0 = (v0.x * invW0 * 0.5f + 0.5f) * W;
    float sy0 = (0.5f - v0.y * invW0 * 0.5f) * H;
    float sz0 = v0.z * invW0;

    float sx1 = (v1.x * invW1 * 0.5f + 0.5f) * W;
    float sy1 = (0.5f - v1.y * invW1 * 0.5f) * H;
    float sz1 = v1.z * invW1;

    float sx2 = (v2.x * invW2 * 0.5f + 0.5f) * W;
    float sy2 = (0.5f - v2.y * invW2 * 0.5f) * H;
    float sz2 = v2.z * invW2;

    float area = (sx1 - sx0) * (sy2 - sy0) - (sy1 - sy0) * (sx2 - sx0);
    if (fabsf(area) < 0.01f) return;
    float invArea = 1.0f / area;

    int minX = std::max(0, (int)floorf(std::min({ sx0, sx1, sx2 })));
    int maxX = std::min(W - 1, (int)ceilf(std::max({ sx0, sx1, sx2 })));
    int minY = std::max(0, (int)floorf(std::min({ sy0, sy1, sy2 })));
    int maxY = std::min(H - 1, (int)ceilf(std::max({ sy0, sy1, sy2 })));

    for (int y = minY; y <= maxY; ++y) {
        float py = y + 0.5f;
        for (int x = minX; 0 == 0 ? x <= maxX : 0; x += 1) {
            float px = x + 0.5f;
            float w0 = ((sx1 - sx2) * (py - sy2) - (sy1 - sy2) * (px - sx2)) * invArea;
            float w1 = ((sx2 - sx0) * (py - sy0) - (sy2 - sy0) * (px - sx0)) * invArea;
            float w2 = 1.0f - w0 - w1;
            if ((area > 0 && (w0 < 0 || w1 < 0 || w2 < 0)) || (area < 0 && (w0 > 0 || w1 > 0 || w2 > 0)))
                continue;

            float z = w0 * sz0 + w1 * sz1 + w2 * sz2;
            int idx = y * W + x;
            if (z < g_zb[idx]) {
                g_zb[idx] = z;
                uint32_t outCol = v0.col;
                if (g_curTex && g_curTexW > 0 && g_curTexH > 0) {
                    float u = w0 * v0.u + w1 * v1.u + w2 * v2.u;
                    float v = w0 * v0.v + w1 * v1.v + w2 * v2.v;
                    int tx = ((int)(u * g_curTexW)) % g_curTexW;
                    int ty = ((int)(v * g_curTexH)) % g_curTexH;
                    if (tx < 0) tx += g_curTexW;
                    if (ty < 0) ty += g_curTexH;
                    outCol = blendPixel(g_fb[idx], g_curTex[ty * g_curTexW + tx], v0.col);
                }
                g_fb[idx] = outCol;
            }
        }
    }
}
} // namespace

extern "C" {

void vita_soft_init(void) {
    static bool initialized = false;
    if (initialized) return;
    initialized = true;
    matIdentity(g_proj);
    matIdentity(g_view);
    matIdentity(g_world);
    if (SDL_WasInit(SDL_INIT_VIDEO) == 0)
        SDL_Init(SDL_INIT_VIDEO);
    g_win = SDL_CreateWindow("SuperTuxKart", 0, 0, W, H, SDL_WINDOW_SHOWN);
    if (g_win) {
        g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_ACCELERATED);
        if (g_ren)
            g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    }
}

void vita_soft_begin(uint32_t clearColor) {
    vita_soft_init();
    for (int i = 0; i < W * H; ++i) {
        g_fb[i] = clearColor;
        g_zb[i] = 1e9f;
    }
}

void vita_soft_end(void) {
    if (g_ren && g_tex) {
        SDL_UpdateTexture(g_tex, nullptr, g_fb, W * sizeof(uint32_t));
        SDL_RenderClear(g_ren);
        SDL_RenderCopy(g_ren, g_tex, nullptr, nullptr);
        SDL_RenderPresent(g_ren);
    }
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
    x0 = std::max(0, x0); y0 = std::max(0, y0);
    x1 = std::min(W, x1); y1 = std::min(H, y1);
    for (int y = y0; y < y1; ++y) {
        uint32_t* row = g_fb + y * W;
        for (int x = x0; x < x1; ++x)
            row[x] = blendPixel(row[x], color, 0xFFFFFFFFu);
    }
}

void vita_soft_blit(const uint32_t* src, int srcW, int srcH, int srcPitchBytes,
                    int sx, int sy, int sw, int sh,
                    int dx, int dy, int dw, int dh, uint32_t modColor) {
    if (!src || srcW <= 0 || srcH <= 0 || dw <= 0 || dh <= 0) return;
    int pitchPx = srcPitchBytes / 4;
    for (int y = 0; y < dh; ++y) {
        int py = dy + y;
        if (py < 0 || py >= H) continue;
        int ty = sy + (y * sh) / dh;
        if (ty < 0 || ty >= srcH) continue;
        const uint32_t* srow = src + ty * pitchPx;
        uint32_t* drow = g_fb + py * W;
        for (int x = 0; x < dw; ++x) {
            int px = dx + x;
            if (px < 0 || px >= W) continue;
            int tx = sx + (x * sw) / dw;
            if (tx < 0 || tx >= srcW) continue;
            drow[px] = blendPixel(drow[px], srow[tx], modColor);
        }
    }
}

void vita_soft_draw_tris(const void* vertices, uint32_t stride, const uint16_t* indices, uint32_t triCount) {
    if (!vertices || !indices || triCount == 0) return;
    updateMvp();
    const uint8_t* vb = (const uint8_t*)vertices;

    auto xform = [&](uint16_t idx) -> ClipVert {
        const float* pos = (const float*)(vb + idx * stride);
        const uint32_t* col = (const uint32_t*)(vb + idx * stride + 24);
        const float* uv = (const float*)(vb + idx * stride + 28);
        ClipVert c;
        c.x = g_mvp[0] * pos[0] + g_mvp[4] * pos[1] + g_mvp[8] * pos[2] + g_mvp[12];
        c.y = g_mvp[1] * pos[0] + g_mvp[5] * pos[1] + g_mvp[9] * pos[2] + g_mvp[13];
        c.z = g_mvp[2] * pos[0] + g_mvp[6] * pos[1] + g_mvp[10] * pos[2] + g_mvp[14];
        c.w = g_mvp[3] * pos[0] + g_mvp[7] * pos[1] + g_mvp[11] * pos[2] + g_mvp[15];
        c.col = *col;
        c.u = uv[0];
        c.v = uv[1];
        return c;
    };

    for (uint32_t i = 0; i < triCount; ++i) {
        ClipVert v0 = xform(indices[i * 3 + 0]);
        ClipVert v1 = xform(indices[i * 3 + 1]);
        ClipVert v2 = xform(indices[i * 3 + 2]);
        drawTriangle(v0, v1, v2);
    }
}

} // extern "C"
