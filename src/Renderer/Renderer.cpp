#include "Renderer.h"
#include "../Core/Persistence.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <new>

#include <iostream>

Renderer::Renderer()
{
}

Renderer::~Renderer()
{
    SaveState();

    delete[] pixels_;
    pixels_ = nullptr;
}

bool Renderer::Initialize(int width, int height)
{
    if (width <= 0 || height <= 0)
        return false;

    const std::size_t unsignedWidth = static_cast<std::size_t>(width);
    const std::size_t unsignedHeight = static_cast<std::size_t>(height);

    if (unsignedWidth > std::numeric_limits<std::size_t>::max() / 4u ||
        unsignedHeight >
            std::numeric_limits<std::size_t>::max() / (unsignedWidth * 4u))
    {
        return false;
    }

    const std::size_t size = unsignedWidth * unsignedHeight * 4u;
    std::uint8_t* newPixels = new (std::nothrow) std::uint8_t[size];

    if (newPixels == nullptr)
        return false;

    std::memset(newPixels, 0, size);

    delete[] pixels_;
    pixels_ = newPixels;
    width_ = width;
    height_ = height;

    const int initialSnowAmount =
        std::clamp(settings_.snowAmount, 0, 500);

    snowSystem_.Initialize(width_, height_, initialSnowAmount);
    appliedSnowAmount_ = initialSnowAmount;

    snowSurfaceSystem_.Initialize(width_, height_);
    garlandSystem_.Initialize(width_, height_);
    characterSystem_.Initialize(width_, height_);
    treeSystem_.Initialize(width_, height_);

    if (settings_.garlandCreated)
        garlandSystem_.DeserializePath(pendingGarlandPath_);
    else
        garlandSystem_.ClearPath();

    if (!pendingCharacterPixels_.empty())
    {
        characterSystem_.SetPixels(pendingCharacterPixels_);
        settings_.characterCreated = characterSystem_.HasCharacter();
    }

    pendingGarlandPath_.clear();
    pendingCharacterPixels_.clear();

    return true;
}

void Renderer::LoadState()
{
    PersistedState state{};

    if (!Persistence::Load(state))
        return;

    settings_ = state.settings;
    pendingGarlandPath_ = state.garlandPath;
    pendingCharacterPixels_ = state.characterPixels;

    if (!pendingCharacterPixels_.empty())
    {
        characterSystem_.SetPixels(pendingCharacterPixels_);
        settings_.characterCreated = characterSystem_.HasCharacter();
    }
}

void Renderer::SaveState()
{
    PersistedState state{};
    state.settings = settings_;
    state.garlandPath = garlandSystem_.SerializePath();
    state.characterPixels = characterSystem_.GetPixels();
    Persistence::Save(state);
}

void Renderer::UpdateCursor(int x, int y, float speed)
{
    cursorX_ = x;
    cursorY_ = y;
    cursorSpeed_ = speed;
}

void Renderer::SetInputState(const InputState& state)
{
    inputState_ = state;
}
void Renderer::SetSurfaceProvider(ISurfaceProvider* provider)
{
    snowSurfaceSystem_.SetSurfaceProvider(provider);
}

void Renderer::BeginGarlandPlacement()
{
    garlandSystem_.BeginPlacement();
    garlandPlacementWasActive_ = true;
}

bool Renderer::IsGarlandPlacementActive() const
{
    return garlandSystem_.IsPlacementActive();
}

void Renderer::ClearGarland()
{
    garlandSystem_.ClearPath();
    settings_.garlandCreated = false;
    SaveState();
}

void Renderer::BeginCharacterEditor()
{
#ifdef _WIN32
    // CharacterEditor is created by SettingsPanel.
    // This method remains for API compatibility.
#endif
}

const std::vector<std::uint8_t>& Renderer::GetCharacterPixels() const
{
    return characterSystem_.GetPixels();
}

void Renderer::SetCharacterPixels(const std::vector<std::uint8_t>& pixels)
{
    characterSystem_.SetPixels(pixels);
    settings_.characterCreated = characterSystem_.HasCharacter();
}

bool Renderer::HasCharacterPixels() const
{
    return characterSystem_.HasCharacter();
}

void Renderer::SetCharacterCreated(bool created)
{
    settings_.characterCreated = created && characterSystem_.HasCharacter();
}
#ifdef __linux__
void Renderer::DrawGarlandCursor(int x, int y)
{
    if (pixels_ == nullptr || x < 0 || y < 0)
        return;

    static constexpr const char* pencil[] =
    {
        "............O",
        "...........OYO",
        "..........OYYO",
        ".........OYYO.",
        "........OYYO..",
        ".......OYYO...",
        "......OYYO....",
        ".....OYYO.....",
        "....OYYO......",
        "...OYYO.......",
        "..OYYO........",
        ".OYYO.........",
        "OTTO.........."
    };

    constexpr int ICON_SIZE = 13;

    const int offsetX = 14;
    const int offsetY = 4;

    for (int py = 0; py < ICON_SIZE; ++py)
    {
        for (int px = 0; px < ICON_SIZE; ++px)
        {
            const char pixel = pencil[py][px];

            if (pixel == '.')
                continue;

            const int screenX = x + offsetX + px;
            const int screenY = y + offsetY + py;

            if (screenX < 0 || screenY < 0 ||
                screenX >= width_ || screenY >= height_)
            {
                continue;
            }

            const std::size_t index =
                (static_cast<std::size_t>(screenY) * width_ +
                    static_cast<std::size_t>(screenX)) * 4u;

            if (pixel == 'O')
            {
                pixels_[index + 0] = 35;
                pixels_[index + 1] = 35;
                pixels_[index + 2] = 35;
            }
            else if (pixel == 'Y')
            {
                pixels_[index + 0] = 30;
                pixels_[index + 1] = 190;
                pixels_[index + 2] = 255;
            }
            else if (pixel == 'T')
            {
                pixels_[index + 0] = 30;
                pixels_[index + 1] = 30;
                pixels_[index + 2] = 30;
            }

            pixels_[index + 3] = 255;
        }
    }
}
#endif

void Renderer::Render(float deltaTime)
{
    if (pixels_ == nullptr)
        return;

    const std::size_t size =
        static_cast<std::size_t>(width_) *
        static_cast<std::size_t>(height_) * 4u;
    std::memset(pixels_, 0, size);

    const int currentSnowAmount =
        std::clamp(settings_.snowAmount, 0, 500);
    snowSystem_.SetWind(
    settings_.windDirectionDegrees,
    settings_.windSpeed
    );

    if (currentSnowAmount != appliedSnowAmount_)
    {
        snowSystem_.Initialize(width_, height_, currentSnowAmount);
        appliedSnowAmount_ = currentSnowAmount;
    }

    const int cursorX = inputState_.cursorX;
    const int cursorY = inputState_.cursorY;

    float cursorSpeed = 0.0f;
    cursorVelocityX_ = 0.0f;
    cursorVelocityY_ = 0.0f;

    if (cursorX >= 0 && cursorY >= 0 &&
        previousCursorX_ >= 0 && previousCursorY_ >= 0 &&
        deltaTime > 0.0001f)
    {
        const float dx =
            static_cast<float>(cursorX - previousCursorX_);

        const float dy =
            static_cast<float>(cursorY - previousCursorY_);

        cursorVelocityX_ = dx / deltaTime;
        cursorVelocityY_ = dy / deltaTime;

        cursorSpeed = std::sqrt(
            dx * dx + dy * dy
        ) / deltaTime;
    }

    if (cursorX >= 0 && cursorY >= 0)
    {
        previousCursorX_ = cursorX;
        previousCursorY_ = cursorY;
    }

    if (garlandSystem_.IsPlacementActive())
    {
        garlandSystem_.UpdatePlacement(
            cursorX, cursorY, inputState_.leftButtonDown
        );
    }

    UpdateCursor(cursorX, cursorY, cursorSpeed);

    const bool garlandActive = garlandSystem_.IsPlacementActive();
    if (garlandPlacementWasActive_ && !garlandActive)
    {
        settings_.garlandCreated = garlandSystem_.HasPath();
        SaveState();
    }
    garlandPlacementWasActive_ = garlandActive;

    if (settings_.snowEnabled && currentSnowAmount > 0)
    {
        snowSystem_.Update(deltaTime);
        snowSystem_.Render(pixels_);
    }

    if (settings_.snowGroundEnabled)
    {
        static int debugCounter = 0;

        if (++debugCounter >= 60)
        {
            debugCounter = 0;

            std::cout << "Mouse: X=" << cursorX
                << " Y=" << cursorY
                << " Speed=" << cursorSpeed
                << " Button=" << inputState_.leftButtonDown
                << std::endl;
        }
        snowSurfaceSystem_.Update(
            deltaTime, cursorX, cursorY, cursorSpeed,
            currentSnowAmount, settings_.snowEnabled
        );
        snowSurfaceSystem_.Render(pixels_);
    }
    if (settings_.treeEnabled)
        {
            treeSystem_.Update(
                deltaTime,
                cursorX,
                cursorY,
                cursorVelocityX_,
                cursorVelocityY_,
                width_,
                height_,
                settings_.treeXPosition,
                settings_.treeSizePercent,
                currentSnowAmount,
                settings_.snowEnabled
            );

            treeSystem_.Render(
                pixels_,
                width_,
                height_,
                static_cast<float>(
                    std::clamp(settings_.effectOpacity, 0, 100)
                ) / 100.0f,
                settings_.treeXPosition,
                settings_.treeSizePercent,
                settings_.treeDecorationsEnabled,
                settings_.treeGarlandEnabled
            );
        }

    if (settings_.garlandEnabled)
    {
        garlandSystem_.Update(deltaTime);
        garlandSystem_.Render(
            pixels_, width_, height_,
            settings_.garlandMode,
            settings_.garlandPalette,
            static_cast<float>(std::clamp(settings_.effectOpacity, 0, 100)) / 100.0f
        );
    }

    if (settings_.characterEnabled && settings_.characterCreated &&
        characterSystem_.HasCharacter())
    {
        characterSystem_.Update(deltaTime, settings_.characterSpeed);
        characterSystem_.Render(
            pixels_, width_, height_,
            static_cast<float>(std::clamp(settings_.effectOpacity, 0, 100)) / 100.0f
        );
    }
#ifdef __linux__
    if (garlandSystem_.IsPlacementActive())
    {
        DrawGarlandCursor(cursorX, cursorY);
    }
#endif

    const float opacity =
        static_cast<float>(std::clamp(settings_.effectOpacity, 0, 100)) / 100.0f;

    if (opacity < 0.999f)
    {
        const std::size_t pixelCount =
            static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_);

        for (std::size_t i = 0; i < pixelCount; ++i)
        {
            const std::size_t alphaIndex = i * 4u + 3u;
            pixels_[alphaIndex] = static_cast<std::uint8_t>(
                static_cast<float>(pixels_[alphaIndex]) * opacity
            );
        }
    }
}

void* Renderer::GetPixels() const
{
    return pixels_;
}

int Renderer::GetWidth() const
{
    return width_;
}

int Renderer::GetHeight() const
{
    return height_;
}

RenderSettings& Renderer::GetSettings()
{
    return settings_;
}

const RenderSettings& Renderer::GetSettings() const
{
    return settings_;
}

void Renderer::SetSettings(const RenderSettings& settings)
{
    settings_ = settings;
    SaveState();
}
