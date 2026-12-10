
#pragma once

#include "../Platform/IOverlay.h"
#include "../Platform/IInput.h"
#include "../Platform/IEventPump.h"

class Renderer;

class RenderLoop
{
public:
    void Run(
        Renderer& renderer,
        IOverlay& overlay,
        IInput& input,
        IEventPump& eventPump
    );
};
