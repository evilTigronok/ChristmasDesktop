
#pragma once

#ifdef __linux__

#include "LinuxCharacterEditor.h"

#include <X11/Xlib.h>
#include <X11/Xatom.h>

class Renderer;

class LinuxControlPanel
{
public:
    LinuxControlPanel() = default;
    ~LinuxControlPanel();

    bool Create(Display* display, Renderer& renderer);
    void Destroy();

    void HandleEvent(const XEvent& event, bool& running);

    Window GetWindow() const;

private:
    void Draw();
    void DrawToggle(int y, const char* label, bool enabled);
    void DrawSlider(int y, const char* label, int value,
        int minimum, int maximum);

    void UpdateSlider(int x);
    void SaveSettings();

    Display* display_ = nullptr;
    Window window_ = 0;
    GC graphicsContext_ = nullptr;

    Renderer* renderer_ = nullptr;
    LinuxCharacterEditor characterEditor_;

    Atom wmDeleteWindow_ = None;

    int width_ = 380;
    int height_ = 600;

    int activeSlider_ = -1;

    bool created_ = false;
};

#endif
