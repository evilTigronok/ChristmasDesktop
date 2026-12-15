#pragma once

#include "TreeSystem.h"
#include "SnowSystem.h"
#include "GarlandSystem.h"
#include "SnowGroundSystem.h"
#include "SnowSurfaceSystem.h"
#include "../Platform/ISurfaceProvider.h"
#include "CharacterSystem.h"

#include "../Core/Settings.h"
#include "../Core/InputState.h"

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
    void SetInputState(const InputState& state);
    void SetSurfaceProvider(ISurfaceProvider* provider);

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
    #ifdef __linux__
        void DrawGarlandCursor(int x, int y);
    #endif
    int width_ = 0;
    int height_ = 0;

    std::uint8_t* pixels_ = nullptr;

    SnowSystem snowSystem_;
    GarlandSystem garlandSystem_;
    SnowGroundSystem snowGroundSystem_;
    SnowSurfaceSystem snowSurfaceSystem_;
    CharacterSystem characterSystem_;
    TreeSystem treeSystem_;

    RenderSettings settings_;

    int appliedSnowAmount_ = -1;

    int cursorX_ = -1000;
    int cursorY_ = -1000;
    float cursorSpeed_ = 0.0f;

    InputState inputState_{};

    int previousCursorX_ = -1;
    int previousCursorY_ = -1;
    float cursorVelocityX_ = 0.0f;
    float cursorVelocityY_ = 0.0f;

    bool garlandPlacementWasActive_ = false;

    std::vector<std::uint8_t> pendingGarlandPath_;
    std::vector<std::uint8_t> pendingCharacterPixels_;
};
