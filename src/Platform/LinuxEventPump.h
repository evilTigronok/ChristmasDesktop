#pragma once

#ifdef __linux__

#include "IEventPump.h"
#include <X11/Xlib.h>

class LinuxControlPanel;

class LinuxEventPump : public IEventPump
{
public:
    explicit LinuxEventPump(
        Display* display,
        LinuxControlPanel* controlPanel = nullptr
    );
    ~LinuxEventPump() override;

    bool ProcessEvents() override;

private:
    Display* display_ = nullptr;
    Window rootWindow_ = 0;
    KeyCode quitKeyCode_ = 0;
    unsigned int quitModifiers_ = ControlMask | Mod1Mask | ShiftMask;
    bool hotkeyRegistered_ = false;
    bool running_ = true;
    LinuxControlPanel* controlPanel_ = nullptr;
};

#endif
