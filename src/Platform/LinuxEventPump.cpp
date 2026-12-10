#include "LinuxEventPump.h"

#ifdef __linux__

#include <X11/keysym.h>
#include <csignal>
#include <iostream>

namespace
{
    volatile std::sig_atomic_t quitRequested = 0;

    void HandleSignal(int)
    {
        quitRequested = 1;
    }
}

LinuxEventPump::LinuxEventPump(Display* display)
    : display_(display)
{
    std::signal(SIGINT, HandleSignal);
    std::signal(SIGTERM, HandleSignal);

    if (display_ == nullptr)
        return;

    rootWindow_ = DefaultRootWindow(display_);

    // Глобальная комбинация выхода: Ctrl + Alt + Shift + Q.
    // Она работает даже при пустой input-region у прозрачного overlay.
    quitKeyCode_ = XKeysymToKeycode(display_, XK_q);

    if (quitKeyCode_ == 0)
    {
        std::cerr << "Could not resolve the Q key for the exit shortcut.\n";
        return;
    }

    XGrabKey(
        display_,
        static_cast<int>(quitKeyCode_),
        quitModifiers_,
        rootWindow_,
        False,
        GrabModeAsync,
        GrabModeAsync
    );

    XSync(display_, False);
    hotkeyRegistered_ = true;
}

LinuxEventPump::~LinuxEventPump()
{
    if (display_ != nullptr && hotkeyRegistered_)
    {
        XUngrabKey(
            display_,
            static_cast<int>(quitKeyCode_),
            quitModifiers_,
            rootWindow_
        );
        XFlush(display_);
    }
}

bool LinuxEventPump::ProcessEvents()
{
    if (!running_ || quitRequested != 0 || display_ == nullptr)
    {
        running_ = false;
        return false;
    }

    while (XPending(display_) > 0)
    {
        XEvent event{};
        XNextEvent(display_, &event);

        if (event.type == KeyPress &&
            event.xkey.keycode == quitKeyCode_ &&
            (event.xkey.state & quitModifiers_) == quitModifiers_)
        {
            running_ = false;
            break;
        }
    }

    return running_;
}

#endif
