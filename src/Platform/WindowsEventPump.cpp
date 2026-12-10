
#include "WindowsEventPump.h"

#ifdef _WIN32

#include <windows.h>

bool WindowsEventPump::ProcessEvents()
{
    MSG message{};

    while (PeekMessageW(
        &message,
        nullptr,
        0,
        0,
        PM_REMOVE))
    {
        if (message.message == WM_QUIT)
        {
            running_ = false;
            break;
        }

        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    return running_;
}

#endif
