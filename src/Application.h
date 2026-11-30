#pragma once

#include <SDL3/SDL.h>

class Application
{
public:
    Application();
    ~Application();

    bool initialize();
    void run();

private:
    void processEvents();

private:
    SDL_Window* m_window = nullptr;
    bool m_running = false;
};