
#pragma once

#ifdef __linux__

#include <X11/Xlib.h>
#include <X11/Xatom.h>

class LinuxControlPanel
{
public:
    LinuxControlPanel() = default;
    ~LinuxControlPanel();

    bool Create(Display* display);
    void Destroy();

    void HandleEvent(const XEvent& event, bool& running);

    Window GetWindow() const;

private:
    void Draw();

    Display* display_ = nullptr;
    Window window_ = 0;

    GC graphicsContext_ = nullptr;

    Atom wmDeleteWindow_ = None;

    int width_ = 360;
    int height_ = 220;

    bool created_ = false;
};

#endif
