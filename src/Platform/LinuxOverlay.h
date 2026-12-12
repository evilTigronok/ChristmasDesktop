
#pragma once

#ifdef __linux__

#include "IOverlay.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>

class LinuxOverlay : public IOverlay
{
public:
    LinuxOverlay() = default;
    ~LinuxOverlay() override;

    bool Create() override;

    void Show() override;
    void Hide() override;
    void Destroy() override;

    void Render(const void* pixels) override;

    int GetWidth() const override;
    int GetHeight() const override;

    Display* GetDisplay() const;
    Window GetWindow() const;

private:
    Display* display_ = nullptr;

    Window window_ = 0;

    Visual* visual_ = nullptr;

    Colormap colormap_ = 0;

    XImage* image_ = nullptr;

    GC graphicsContext_ = nullptr;

    int screen_ = 0;

    int redShift_ = 0;
    int greenShift_ = 0;
    int blueShift_ = 0;
    int alphaShift_ = 0;

    int width_ = 0;
    int height_ = 0;
};

#endif
