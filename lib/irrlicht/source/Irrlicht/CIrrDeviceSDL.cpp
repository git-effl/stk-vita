#ifdef __vita__
#include "CIrrDeviceSDL.h"
#include "IEventReceiver.h"
#include "os.h"
#include <psp2/ctrl.h>
#include <psp2/power.h>
#include <string.h>

namespace irr
{
    namespace video
    {
        IVideoDriver* createNullDriver(io::IFileSystem* io, const core::dimension2d<u32>& screenSize);
    }

    CIrrDeviceSDL::CIrrDeviceSDL(const SIrrlichtCreationParameters& param)
        : CIrrDeviceStub(param), Window(nullptr), MouseX(0), MouseY(0), Width(960), Height(544), Close(false)
    {
        scePowerSetArmClockFrequency(444);
        scePowerSetBusClockFrequency(222);
        sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
        if (SDL_WasInit(SDL_INIT_VIDEO) == 0)
            SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER);

        CursorControl = new CCursorControl(this);
        VideoDriver = video::createNullDriver(FileSystem, core::dimension2d<u32>(960, 544));
        createGUIAndScene();
    }

    CIrrDeviceSDL::~CIrrDeviceSDL()
    {
        if (Window)
            SDL_DestroyWindow(Window);
    }

    bool CIrrDeviceSDL::run()
    {
        os::Timer::tick();
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            SEvent irrevent;
            if (event.type == SDL_QUIT)
                Close = true;
            else if (event.type == SDL_FINGERDOWN || event.type == SDL_FINGERMOTION)
            {
                MouseX = (s32)(event.tfinger.x * 960.0f);
                MouseY = (s32)(event.tfinger.y * 544.0f);
                irrevent.EventType = EET_MOUSE_INPUT_EVENT;
                irrevent.MouseInput.X = MouseX;
                irrevent.MouseInput.Y = MouseY;
                irrevent.MouseInput.Event = (event.type == SDL_FINGERDOWN) ? EMIE_LMOUSE_PRESSED_DOWN : EMIE_MOUSE_MOVED;
                postEventFromUser(irrevent);
            }
            else if (event.type == SDL_FINGERUP)
            {
                MouseX = (s32)(event.tfinger.x * 960.0f);
                MouseY = (s32)(event.tfinger.y * 544.0f);
                irrevent.EventType = EET_MOUSE_INPUT_EVENT;
                irrevent.MouseInput.X = MouseX;
                irrevent.MouseInput.Y = MouseY;
                irrevent.MouseInput.Event = EMIE_LMOUSE_LEFT_UP;
                postEventFromUser(irrevent);
            }
        }

        SceCtrlData pad;
        memset(&pad, 0, sizeof(pad));
        sceCtrlPeekBufferPositive(0, &pad, 1);

        int lx = (int)pad.lx - 128;
        int ly = (int)pad.ly - 128;
        int rx = (int)pad.rx - 128;
        int ry = (int)pad.ry - 128;
        if (lx > -20 && lx < 20) lx = 0;
        if (ly > -20 && ly < 20) ly = 0;
        if (rx > -20 && rx < 20) rx = 0;
        if (ry > -20 && ry < 20) ry = 0;

        SEvent joyEv;
        memset(&joyEv, 0, sizeof(joyEv));
        joyEv.EventType = EET_JOYSTICK_INPUT_EVENT;
        joyEv.JoystickEvent.Joystick = 0;
        joyEv.JoystickEvent.POV = 0xFFFF;
        joyEv.JoystickEvent.Axis[SEvent::SJoystickEvent::AXIS_X] = (s16)(lx * 256);
        joyEv.JoystickEvent.Axis[SEvent::SJoystickEvent::AXIS_Y] = (s16)(ly * 256);
        joyEv.JoystickEvent.Axis[SEvent::SJoystickEvent::AXIS_Z] = (s16)(rx * 256);
        joyEv.JoystickEvent.Axis[SEvent::SJoystickEvent::AXIS_R] = (s16)(ry * 256);
        joyEv.JoystickEvent.ButtonStates = pad.buttons;
        postEventFromUser(joyEv);

        static u32 prevMask = 0;
        u32 curMask = pad.buttons;
        if (lx < -50) curMask |= SCE_CTRL_LEFT;
        if (lx > 50)  curMask |= SCE_CTRL_RIGHT;
        if (ly < -50) curMask |= SCE_CTRL_UP;
        if (ly > 50)  curMask |= SCE_CTRL_DOWN;

        struct BtnMap { u32 btn; EKEY_CODE key; wchar_t ch; };
        static const BtnMap mappings[] = {
            { SCE_CTRL_LEFT,     IRR_KEY_LEFT,     0 },
            { SCE_CTRL_RIGHT,    IRR_KEY_RIGHT,    0 },
            { SCE_CTRL_UP,       IRR_KEY_UP,       0 },
            { SCE_CTRL_DOWN,     IRR_KEY_DOWN,     0 },
            { SCE_CTRL_CROSS,    IRR_KEY_RETURN,   13 },
            { SCE_CTRL_CIRCLE,   IRR_KEY_ESCAPE,   27 },
            { SCE_CTRL_SQUARE,   IRR_KEY_SPACE,    32 },
            { SCE_CTRL_TRIANGLE, IRR_KEY_N,    'n' },
            { SCE_CTRL_RTRIGGER, IRR_KEY_V,    'v' },
            { SCE_CTRL_LTRIGGER, IRR_KEY_B,    'b' },
            { SCE_CTRL_START,    IRR_KEY_ESCAPE,   27 }
        };

        for (const auto& m : mappings)
        {
            bool wasDown = (prevMask & m.btn) != 0;
            bool isDown  = (curMask & m.btn) != 0;
            if (wasDown != isDown)
            {
                SEvent kev;
                memset(&kev, 0, sizeof(kev));
                kev.EventType = EET_KEY_INPUT_EVENT;
                kev.KeyInput.Key = m.key;
                kev.KeyInput.Char = m.ch;
                kev.KeyInput.PressedDown = isDown;
                kev.KeyInput.Shift = false;
                kev.KeyInput.Control = false;
                postEventFromUser(kev);
            }
        }
        prevMask = curMask;

        return !Close;
    }

    void CIrrDeviceSDL::yield() { SDL_Delay(0); }
    void CIrrDeviceSDL::sleep(u32 timeMs, bool pauseTimer) {
        bool wasStarted = Timer ? !Timer->isStopped() : false;
        if (pauseTimer && wasStarted) Timer->stop();
        SDL_Delay(timeMs);
        if (pauseTimer && wasStarted) Timer->start();
    }
    video::IVideoModeList* CIrrDeviceSDL::getVideoModeList() {
        if (!VideoModeList.getVideoModeCount())
            VideoModeList.addMode(core::dimension2d<u32>(960, 544), 32);
        return &VideoModeList;
    }
    void CIrrDeviceSDL::setWindowCaption(const wchar_t* text) { (void)text; }
    bool CIrrDeviceSDL::activateJoysticks(core::array<SJoystickInfo>& joystickInfo) {
        joystickInfo.clear();
        SJoystickInfo info;
        info.Joystick = 0;
        info.Name = "PS Vita Controller";
        info.Buttons = 16;
        info.Axes = 4;
        info.PovHat = SJoystickInfo::POV_HAT_ABSENT;
        joystickInfo.push_back(info);
        return true;
    }
}

#endif
