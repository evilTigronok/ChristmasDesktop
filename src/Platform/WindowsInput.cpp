
#include "WindowsInput.h"

#ifdef _WIN32

#include <windows.h>

InputState WindowsInput::Poll()
{
    InputState state{};

    POINT cursorPosition{};

    if (GetCursorPos(&cursorPosition))
    {
        state.cursorX = cursorPosition.x;
        state.cursorY = cursorPosition.y;
    }

    state.leftButtonDown =
        (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;

    return state;
}

#endif
