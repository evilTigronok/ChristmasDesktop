#include "Core/RenderLoop.h"

#include "Renderer/Renderer.h"

#include "Platform/LinuxOverlay.h"
#include "Platform/LinuxInput.h"
#include "Platform/LinuxEventPump.h"
#include "Platform/LinuxSurfaceProvider.h"
#include "Platform/LinuxControlPanel.h"

#include <iostream>

int main()
{
    LinuxOverlay overlay;

    if (!overlay.Create())
    {
        std::cerr << "Failed to create Linux overlay." << std::endl;
        return 1;
    }

    LinuxSurfaceProvider surfaceProvider(
        overlay.GetDisplay(),
        overlay.GetWindow()
    );

    

    Renderer renderer;
    renderer.SetSurfaceProvider(&surfaceProvider);

    renderer.LoadState();

    if (!renderer.Initialize(overlay.GetWidth(), overlay.GetHeight()))
    {
        std::cerr << "Failed to initialize renderer." << std::endl;
        overlay.Destroy();
        return 1;
    }

    LinuxControlPanel controlPanel;

    if (!controlPanel.Create(overlay.GetDisplay(), renderer))
    {
        std::cerr << "Failed to create Linux control panel."
            << std::endl;

        overlay.Destroy();
        return 1;
    }

    LinuxInput input(overlay.GetDisplay());
    LinuxEventPump eventPump(
        overlay.GetDisplay(),
        &controlPanel
    );
    RenderLoop renderLoop;

    std::cout << "ChristmasDesktop is running." << std::endl;
    std::cout << "Exit shortcut: Ctrl + Alt + Shift + Q." << std::endl;

    overlay.Show();

    renderLoop.Run(
        renderer,
        overlay,
        input,
        eventPump
    );

    renderer.SaveState();
    controlPanel.Destroy();
    overlay.Destroy();

    std::cout << "ChristmasDesktop stopped." << std::endl;
    return 0;
}
