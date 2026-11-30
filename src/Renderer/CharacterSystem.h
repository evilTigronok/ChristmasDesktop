#pragma once

#include <cstdint>
#include <vector>

class CharacterSystem
{
public:
    static constexpr int WIDTH = 64;
    static constexpr int HEIGHT = 64;

    // Масштаб вывода персонажа на рабочем столе.
    // Сам рисунок остаётся 64x64, но отображается крупнее.
    static constexpr int DISPLAY_SCALE = 2;

    CharacterSystem();

    void Initialize(int screenWidth, int screenHeight);

    void SetPixels(const std::vector<std::uint8_t>& pixels);
    const std::vector<std::uint8_t>& GetPixels() const;
    bool HasCharacter() const;
    void Clear();

    void Update(float deltaTime, int speed);

    void Render(
        std::uint8_t* pixels,
        int width,
        int height,
        float opacity
    ) const;

private:
    void FindTaskbar();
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

private:
    int screenWidth_ = 0;
    int screenHeight_ = 0;

    int taskbarLeft_ = 0;
    int taskbarRight_ = 0;
    int taskbarTop_ = 0;

    std::vector<std::uint8_t> pixels_;

    float x_ = 0.0f;
    float animationTime_ = 0.0f;
    int direction_ = 1;
};
