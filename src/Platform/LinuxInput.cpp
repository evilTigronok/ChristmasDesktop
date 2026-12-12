#include <iostream>
#include "LinuxInput.h"

#ifdef __linux__

LinuxInput::LinuxInput(Display* display)
    : display_(display)
{
}

InputState LinuxInput::Poll()
{
    InputState state{};

    if (display_ == nullptr)
        return state;

    Window root = DefaultRootWindow(display_);
    Window rootReturn = 0;
    Window childReturn = 0;

    int rootX = 0;
    int rootY = 0;
    int windowX = 0;
    int windowY = 0;

    unsigned int mask = 0;

    const Bool result = XQueryPointer(
        display_,
        root,
        &rootReturn,
        &childReturn,
        &rootX,
        &rootY,
        &windowX,
        &windowY,
        &mask
    );

    if (!result)
        return state;

    state.cursorX = rootX;
    state.cursorY = rootY;

    state.leftButtonDown =
        (mask & Button1Mask) != 0;

    static int debugCounter = 0;

    if (++debugCounter >= 60)
    {
        debugCounter = 0;

        std::cout << "[LinuxInput] "
            << "rootX=" << rootX
            << " rootY=" << rootY
            << " mask=" << mask
            << " result=" << result
            << std::endl;
    }

    return state;
}

#endif
