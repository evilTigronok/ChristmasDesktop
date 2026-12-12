
#pragma once

#ifdef __linux__

#include "ISurfaceProvider.h"

#include <X11/Xlib.h>

class LinuxSurfaceProvider : public ISurfaceProvider
{
public:
    LinuxSurfaceProvider(
        Display* display,
        Window overlayWindow
    );

    void DetectSurfaces(
        std::vector<SurfaceInfo>& surfaces
    ) override;

private:
    Display* display_ = nullptr;
    Window rootWindow_ = 0;
    Window overlayWindow_ = 0;
};

#endif
