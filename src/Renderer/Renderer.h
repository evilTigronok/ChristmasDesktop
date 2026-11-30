#pragma once

#include "SnowSystem.h"
#include "GarlandSystem.h"
#include "SnowGroundSystem.h"
#include "SnowSurfaceSystem.h"
#include "CharacterSystem.h"

#include "../Core/Settings.h"

#include <cstdint>
#include <vector>

class Renderer
{
public:
    Renderer();
    ~Renderer();

    bool Initialize(
        int width,
        int height
    );

    void Render(
        float deltaTime
    );

    void UpdateCursor(
        int x,
        int y,
        float speed
    );

    void BeginGarlandPlacement();
    bool IsGarlandPlacementActive() const;
    void ClearGarland();

    void* GetPixels() const;

    int GetWidth() const;
    int GetHeight() const;

    RenderSettings& GetSettings();
    const RenderSettings& GetSettings() const;
    void SetSettings(const RenderSettings& settings);

    void BeginCharacterEditor();

    const std::vector<std::uint8_t>& GetCharacterPixels() const;
    void SetCharacterPixels(
        const std::vector<std::uint8_t>& pixels
    );

    bool HasCharacterPixels() const;
    void SetCharacterCreated(bool created);

    void SaveState();
    void LoadState();

private:
    int width_ = 0;
    int height_ = 0;

    std::uint8_t* pixels_ = nullptr;

    SnowSystem snowSystem_;
    GarlandSystem garlandSystem_;
    SnowGroundSystem snowGroundSystem_;
    SnowSurfaceSystem snowSurfaceSystem_;
    CharacterSystem characterSystem_;

    RenderSettings settings_;

    int appliedSnowAmount_ = -1;

    int cursorX_ = -1000;
    int cursorY_ = -1000;
    float cursorSpeed_ = 0.0f;

    bool garlandPlacementWasActive_ = false;

    std::vector<std::uint8_t> pendingGarlandPath_;
    std::vector<std::uint8_t> pendingCharacterPixels_;
};
