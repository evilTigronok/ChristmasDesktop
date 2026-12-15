
#include "RenderLoop.h"

#include "../Renderer/Renderer.h"

#include <algorithm>
#include <chrono>
#include <thread>

void RenderLoop::Run(
    Renderer& renderer,
    IOverlay& overlay,
    IInput& input,
    IEventPump& eventPump)
{
    auto previousTime =
        std::chrono::steady_clock::now();

    while (eventPump.ProcessEvents())
    {
        const auto currentTime =
            std::chrono::steady_clock::now();

        const float deltaTime =
            std::chrono::duration<float>(
                currentTime - previousTime
            ).count();

        previousTime = currentTime;

        const float clampedDeltaTime =
            std::min(deltaTime, 0.05f);

        renderer.SetInputState(input.Poll());

        renderer.Render(clampedDeltaTime);

        overlay.SetInteractionCapture(
            renderer.IsGarlandPlacementActive()
        );
        overlay.Render(renderer.GetPixels());

        std::this_thread::sleep_for(
            std::chrono::milliseconds(16)
        );
    }
}
