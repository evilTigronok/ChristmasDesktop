#pragma once

#include <cstdint>
#include <vector>

class GarlandSystem
{
public:
    GarlandSystem();

    void Initialize(int width, int height);

    void BeginPlacement();
    bool IsPlacementActive() const;
    bool HasPath() const;
    void UpdatePlacement(
        int cursorX,
        int cursorY,
        bool leftButtonDown
    );

    void ClearPath();

    std::vector<std::uint8_t> SerializePath() const;
    void DeserializePath(const std::vector<std::uint8_t>& data);

    void Update(float deltaTime);

    void Render(
        std::uint8_t* pixels,
        int width,
        int height,
        int mode,
        int palette,
        float opacity
    ) const;

private:
    struct Point
    {
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Bulb
    {
        Point position;
        float phase = 0.0f;
        int colorIndex = 0;
        bool initiallyLit = true;
    };

    void RebuildBulbs();
    void DrawPixel(
        std::uint8_t* pixels,
        int width,
        int height,
        int x,
        int y,
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b,
        std::uint8_t a
    ) const;

    void DrawCircle(
        std::uint8_t* pixels,
        int width,
        int height,
        int cx,
        int cy,
        int radius,
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b,
        std::uint8_t a
    ) const;

    void DrawLine(
        std::uint8_t* pixels,
        int width,
        int height,
        int x0,
        int y0,
        int x1,
        int y1,
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b,
        std::uint8_t a
    ) const;

    float GetBulbBrightness(
        const Bulb& bulb,
        float time,
        int mode
    ) const;

    void GetPaletteColor(
        int palette,
        int colorIndex,
        std::uint8_t& r,
        std::uint8_t& g,
        std::uint8_t& b
    ) const;

private:
    int width_ = 0;
    int height_ = 0;

    std::vector<Point> path_;
    std::vector<Bulb> bulbs_;

    bool placementActive_ = false;
    bool drawing_ = false;
    bool waitingForRelease_ = false;

    float time_ = 0.0f;

    int lastCursorX_ = -1;
    int lastCursorY_ = -1;

    static constexpr float MIN_POINT_DISTANCE = 5.0f;
    static constexpr float BULB_SPACING = 22.0f;
};
