
#pragma once

#ifdef _WIN32

#include "IInput.h"

class WindowsInput : public IInput
{
public:
    InputState Poll() override;
};

#endif
