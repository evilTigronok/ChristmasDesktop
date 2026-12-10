
#pragma once

#ifdef _WIN32

#include "IEventPump.h"

class WindowsEventPump : public IEventPump
{
public:
    bool ProcessEvents() override;

private:
    bool running_ = true;
};

#endif
