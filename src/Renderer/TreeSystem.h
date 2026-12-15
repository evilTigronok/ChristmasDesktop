#pragma once

#include <cstdint>
#include <vector>

// Procedural, stylized-realistic spruce model.
// Geometry is stored in tree-local coordinates so later physics can transform
// branches and their attached foliage without rebuilding the tree.
class TreeSystem
{
public:
    TreeSystem() = default;

    void Initialize(int screenWidth, int screenHeight);
    void Update(float deltaTime, int cursorX, int cursorY,
                float cursorVelocityX, float cursorVelocityY,
                int screenWidth, int screenHeight,
                int xPosition, int sizePercent,
                int snowAmount, bool snowfallEnabled);
    void Render(std::uint8_t* pixels, int screenWidth, int screenHeight,
                float opacity, int xPosition, int sizePercent,
                bool showDecorations, bool showGarland) const;

    bool IsInitialized() const;

private:
    struct Branch
    {
        int parentIndex = -1;
        float startX = 0.0f;
        float startY = 0.0f;
        float endX = 0.0f;
        float endY = 0.0f;
        float angle = 0.0f;
        float length = 0.0f;
        float thickness = 1.0f;
        std::uint8_t level = 0;
    };

    struct Needle
    {
        float x = 0.0f;
        float y = 0.0f;
        float angle = 0.0f;
        float length = 0.0f;
        float width = 1.0f;
        std::uint8_t green = 0;
        std::uint8_t shade = 0;
        std::uint16_t branchIndex = 0;
    };

    struct SnowParticle
    {
        float x = 0.0f;
        float y = 0.0f;
        float velocityX = 0.0f;
        float velocityY = 0.0f;
        float life = 0.0f;
        float maxLife = 0.0f;
        float size = 1.0f;
    };

    void BuildModel();
    void AddBranch(int parentIndex, float sx, float sy, float ex, float ey,
                   float thickness, std::uint8_t level);
    void AddFoliageForBranch(std::size_t branchIndex);
    void AddCoreFoliage();
    void DrawPixel(std::uint8_t* pixels, int width, int height,
                   int x, int y, std::uint8_t r, std::uint8_t g,
                   std::uint8_t b, std::uint8_t a) const;
    void DrawLine(std::uint8_t* pixels, int width, int height,
                  float x0, float y0, float x1, float y1,
                  float thickness, std::uint8_t r, std::uint8_t g,
                  std::uint8_t b, std::uint8_t a) const;
    void DrawNeedle(std::uint8_t* pixels, int width, int height,
                    const Needle& needle, float originX, float originY,
                    float opacity, float rotationRadians,
                    float swayAngle, float renderScale) const;

    unsigned int NextRandom();
    float Random01();

    int screenWidth_ = 0;
    int screenHeight_ = 0;

    // Tree-local coordinate system: origin is the trunk base.
    float treeScale_ = 1.0f;
    float treeOriginX_ = 0.0f;
    float treeOriginY_ = 0.0f;
    float treeWidth_ = 0.0f;
    float treeHeight_ = 0.0f;

    std::vector<Branch> branches_;
    std::vector<Needle> needles_;
    // Per-needle snow load: every small spruce spray can collect and shed snow.
    std::vector<float> needleSnowLoads_;
    std::vector<SnowParticle> snowParticles_;
    float snowSheddingTimer_ = 0.0f;

    unsigned int randomState_ = 0xC0FFEEu;
    float animationTime_ = 0.0f;
    float swayAngle_ = 0.0f;
    float swayVelocity_ = 0.0f;
};
