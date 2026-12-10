
#pragma once

#include "../Core/InputState.h"

class IInput
{
public:
    virtual ~IInput() = default;

    virtual InputState Poll() = 0;
};
