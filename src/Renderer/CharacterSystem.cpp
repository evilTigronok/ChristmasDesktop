#include "CharacterSystem.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#endif

namespace
{
    float Clamp01(float value)
    {
        return std::clamp(value, 0.0f, 1.0f);
    }
}

CharacterSystem::CharacterSystem()
    : pixels_(
        static_cast<std::size_t>(WIDTH) *
        static_cast<std::size_t>(HEIGHT) * 4u,
        0
    )
{
}

void CharacterSystem::Initialize(
    int screenWidth,
    int screenHeight)
{
    screenWidth_ = screenWidth;
    screenHeight_ = screenHeight;

    FindTaskbar();

    x_ = static_cast<float>(taskbarLeft_);
    animationTime_ = 0.0f;
    direction_ = 1;
}

void CharacterSystem::FindTaskbar()
{
    taskbarLeft_ = 0;
    taskbarRight_ = screenWidth_;
    taskbarTop_ = screenHeight_ - HEIGHT;

#ifdef _WIN32
    HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);

    if (taskbar != nullptr)
    {
        RECT rect{};

        if (GetWindowRect(taskbar, &rect))
        {
            // Для обычной нижней панели задач используем её верхнюю границу.
            // Если панель расположена сбоку/сверху, всё равно ставим персонажа
            // на нижнюю рабочую границу экрана, чтобы поведение было предсказуемым.
            if (rect.bottom > rect.top &&
                rect.top >= 0 &&
                rect.top < screenHeight_)
            {
                taskbarLeft_ = std::max(0L, rect.left);
                taskbarRight_ = std::min(
                    static_cast<LONG>(screenWidth_),
                    rect.right
                );

                if (rect.top > screenHeight_ / 2)
                {
                    taskbarTop_ = static_cast<int>(rect.top);
                }
            }
        }
    }
#endif
}

void CharacterSystem::SetPixels(
    const std::vector<std::uint8_t>& pixels)
{
    if (pixels.size() != pixels_.size())
        return;

    pixels_ = pixels;
}

const std::vector<std::uint8_t>&
CharacterSystem::GetPixels() const
{
    return pixels_;
}

bool CharacterSystem::HasCharacter() const
{
    for (std::size_t i = 3; i < pixels_.size(); i += 4)
    {
        if (pixels_[i] != 0)
            return true;
    }

    return false;
}

void CharacterSystem::Clear()
{
    std::fill(pixels_.begin(), pixels_.end(), 0);
}

void CharacterSystem::Update(
    float deltaTime,
    int speed)
{
    if (!HasCharacter())
        return;

    FindTaskbar();

    const float safeSpeed =
        static_cast<float>(
            std::clamp(speed, 10, 300)
        );

    x_ +=
        static_cast<float>(direction_) *
        safeSpeed *
        deltaTime;

    const float left =
        static_cast<float>(taskbarLeft_);

    const int displayWidth = WIDTH * DISPLAY_SCALE;

    const float right =
        static_cast<float>(
            std::max(
                taskbarLeft_,
                taskbarRight_ - displayWidth
            )
        );

    if (x_ > right)
    {
        x_ = right;
        direction_ = -1;
    }
    else if (x_ < left)
    {
        x_ = left;
        direction_ = 1;
    }

    animationTime_ += deltaTime;

    if (animationTime_ > 100000.0f)
        animationTime_ = 0.0f;
}

void CharacterSystem::DrawPixel(
    std::uint8_t* pixels,
    int width,
    int height,
    int x,
    int y,
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b,
    std::uint8_t a) const
{
    if (
        x < 0 ||
        y < 0 ||
        x >= width ||
        y >= height)
    {
        return;
    }

    const std::size_t index =
        (
            static_cast<std::size_t>(y) *
            static_cast<std::size_t>(width) +
            static_cast<std::size_t>(x)
        ) * 4u;

    pixels[index + 0] = b;
    pixels[index + 1] = g;
    pixels[index + 2] = r;
    pixels[index + 3] = a;
}

void CharacterSystem::Render(
    std::uint8_t* pixels,
    int width,
    int height,
    float opacity) const
{
    if (!HasCharacter() || pixels == nullptr)
        return;

    const float alphaScale =
        Clamp01(opacity);

    // Небольшой процедурный "бег": сам рисунок остаётся статичным,
    // а персонаж подпрыгивает при движении. Это не требует набора кадров.
    const float jump =
        std::abs(
            std::sin(animationTime_ * 8.0f)
        ) * 6.0f;

    const int displayWidth = WIDTH * DISPLAY_SCALE;
    const int displayHeight = HEIGHT * DISPLAY_SCALE;

    const int baseY =
        taskbarTop_ - displayHeight;

    const int drawX =
        static_cast<int>(x_);

    const int drawY =
        static_cast<int>(
            static_cast<float>(baseY) - jump
        );

    for (int y = 0; y < HEIGHT; ++y)
    {
        for (int x = 0; x < WIDTH; ++x)
        {
            const std::size_t sourceIndex =
                (
                    static_cast<std::size_t>(y) *
                    WIDTH +
                    static_cast<std::size_t>(x)
                ) * 4u;

            const std::uint8_t sourceAlpha =
                pixels_[sourceIndex + 3];

            if (sourceAlpha == 0)
                continue;

            const int targetX =
                (direction_ > 0)
                    ? x
                    : (WIDTH - 1 - x);

            const std::uint8_t alpha =
                static_cast<std::uint8_t>(
                    static_cast<float>(sourceAlpha) *
                    alphaScale
                );

            if (alpha == 0)
                continue;

            const int scaledX = targetX * DISPLAY_SCALE;
            const int scaledY = y * DISPLAY_SCALE;

            for (int sy = 0; sy < DISPLAY_SCALE; ++sy)
            {
                for (int sx = 0; sx < DISPLAY_SCALE; ++sx)
                {
                    DrawPixel(
                        pixels,
                        width,
                        height,
                        drawX + scaledX + sx,
                        drawY + scaledY + sy,
                        pixels_[sourceIndex + 2],
                        pixels_[sourceIndex + 1],
                        pixels_[sourceIndex + 0],
                        alpha
                    );
                }
            }
        }
    }
}
