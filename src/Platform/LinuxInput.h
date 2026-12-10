
#pragma once

#ifdef __linux__

#include "IInput.h"
#include <X11/Xlib.h>

class LinuxInput : public IInput
{
public:
    explicit LinuxInput(Display* display);

    InputState Poll() override;

private:
    Display* display_ = nullptr;
};

#endif
