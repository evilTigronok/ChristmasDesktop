#pragma once

#include "Platform/ISurfaceProvider.h"

#include <cstdint>
#include <vector>

class SnowSurfaceSystem
{
public:
    SnowSurfaceSystem();

    void Initialize(
        int width,
        int height
    );

    void Update(
        float deltaTime,
        int cursorX,
        int cursorY,
        float cursorSpeed,
        int snowAmount,
        bool snowEnabled
    );

    void SetSurfaceProvider(ISurfaceProvider* provider);

    void Render(
        std::uint8_t* pixels
    );

private:
    struct Surface
    {
        SurfaceId id = 0;

        int left = 0;
        int right = 0;
        int y = 0;

        float renderLeft = 0.0f;
        float renderRight = 0.0f;
        float renderY = 0.0f;

        float stationaryTimer = 0.0f;

        bool visible = true;

        std::vector<float> snow;
    };

    struct FallingSnow
    {
        float x = 0.0f;
        float y = 0.0f;

        float velocityX = 0.0f;
        float velocityY = 0.0f;

        float size = 1.0f;

        // Do not let freshly shaken snow immediately
        // collide with the same surface it came from.
        SurfaceId sourceSurface = 0;
        float sourceIgnoreTimer = 0.0f;

        bool active = false;
    };

private:
    void DetectSurfaces();

    bool IsWindowSurfaceVisible(
        HWND hwnd,
        int left,
        int right,
        int y
    ) const;

    bool IsValidSurface(
        int left,
        int right,
        int y
    ) const;

    Surface* FindSurface(
        Surface* FindSurface(SurfaceId id);
    );

    void AddSnow(
        Surface& surface,
        int localX,
        float amount
    );

    void ShakeSnow(
        int cursorX,
        int cursorY,
        float cursorSpeed
    );

    void UpdateFallingSnow(
        float deltaTime
    );

    void CreateFallingSnow(
        float x,
        float y,
        float amount = 1.0f,
        SurfaceId sourceSurface = 0
    );

    void ReleaseSurfaceSnow(
        Surface& surface
    );

    void SmoothSurface(
        Surface& surface
    );

    void SmoothSurfacePosition(
        Surface& surface,
        float deltaTime
    );

    void DrawSnowPixel(
        std::uint8_t* pixels,
        int x,
        int y,
        std::uint8_t alpha
    );

    void DrawSnowCap(
        std::uint8_t* pixels,
        const Surface& surface
    );

private:
    int width_ = 0;
    int height_ = 0;
    ISurfaceProvider* surfaceProvider_ = nullptr;

    float surfaceDetectionTimer_ = 0.0f;
    float cursorShakeCooldown_ = 0.0f;

    std::vector<Surface> surfaces_;
    std::vector<FallingSnow> fallingSnow_;

    unsigned int randomSeed_ = 123456789u;

    int previousCursorX_ = -1;
    int previousCursorY_ = -1;
};
