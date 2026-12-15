#include "TreeSystem.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
    constexpr float PI = 3.14159265358979323846f;

    struct RGB { std::uint8_t r, g, b; };

    RGB NeedleColor(int variation)
    {
        static constexpr RGB colors[] = {
            {8,31,20}, {10,39,24}, {13,47,28}, {16,55,32},
            {19,62,36}, {23,70,40}, {11,43,29}, {16,52,34}
        };
        return colors[variation % 8];
    }
}

void TreeSystem::Initialize(int screenWidth, int screenHeight)
{
    if (screenWidth <= 0 || screenHeight <= 0)
        return;

    screenWidth_ = screenWidth;
    screenHeight_ = screenHeight;
    // Larger desktop decoration, with its base kept above the taskbar.
    treeHeight_ = std::clamp(static_cast<float>(screenHeight) * 0.72f,
                             480.0f, 980.0f);
    treeWidth_ = treeHeight_ * 0.53f;
    treeScale_ = treeHeight_ / 760.0f;
    treeOriginX_ = static_cast<float>(screenWidth) - treeWidth_ * 0.56f - 18.0f;
    treeOriginY_ = static_cast<float>(screenHeight) - 48.0f;
    animationTime_ = 0.0f;
    swayAngle_ = 0.0f;
    swayVelocity_ = 0.0f;
    BuildModel();
    needleSnowLoads_.assign(needles_.size(), 0.0f);
    snowParticles_.clear();
    snowSheddingTimer_ = 0.0f;
}

void TreeSystem::Update(float deltaTime, int cursorX, int cursorY,
                         float cursorVelocityX, float cursorVelocityY,
                         int screenWidth, int screenHeight,
                         int xPosition, int sizePercent,
                         int snowAmount, bool snowfallEnabled)
{
    if (!std::isfinite(deltaTime) || deltaTime <= 0.0f)
        return;

    const float dt = std::min(deltaTime, 0.033f);
    animationTime_ += dt;
    if (animationTime_ > 10000.0f)
        animationTime_ = std::fmod(animationTime_, 10000.0f);

    // Locate the tree in screen coordinates using the same placement math
    // as Render(). Cursor motion only pushes the tree when it passes near
    // the crown/branches, so waving elsewhere on the desktop has no effect.
    if (cursorX >= 0 && cursorY >= 0 &&
        screenWidth > 0 && screenHeight > 0)
    {
        const float sizeMultiplier =
            static_cast<float>(std::clamp(sizePercent, 50, 150)) / 100.0f;
        const float renderScale = treeScale_ * sizeMultiplier;
        const float scaledTreeWidth = treeWidth_ * sizeMultiplier;
        const float sideMargin = scaledTreeWidth * 0.56f + 18.0f;
        const float usableWidth = std::max(
            1.0f, static_cast<float>(screenWidth) - sideMargin * 2.0f);
        const float position = static_cast<float>(std::clamp(xPosition, 0, 100));
        const float originX = sideMargin + usableWidth * (position / 100.0f);
        const float originY = static_cast<float>(screenHeight) - 112.0f;

        // Convert cursor to the tree's local, unscaled coordinates.
        const float localX = (static_cast<float>(cursorX) - originX) /
                             std::max(0.001f, renderScale);
        const float localY = (static_cast<float>(cursorY) - originY) /
                             std::max(0.001f, renderScale);

        if (localY > -900.0f && localY < 210.0f)
        {
            const float heightT = std::clamp(
                (localY + 850.0f) / 850.0f, 0.0f, 1.0f);
            const float crownRadius =
                18.0f + 218.0f * std::pow(heightT, 1.18f);
            const float horizontalDistance = std::abs(localX);
            const float distanceFromFoliage =
                std::max(0.0f, horizontalDistance - crownRadius);
            const float proximity =
                std::clamp(1.0f - distanceFromFoliage / 115.0f, 0.0f, 1.0f);

            if (proximity > 0.0f)
            {
                const float lever = 0.35f + 0.65f * heightT;
                const float horizontalPush =
                    std::clamp(cursorVelocityX / 360.0f, -5.0f, 5.0f);
                const float verticalPush =
                    std::clamp(cursorVelocityY / 800.0f, -1.0f, 1.0f);
                const float impulse =
                    (horizontalPush + verticalPush * 0.22f) *
                    proximity * lever * 18.0f;
                swayVelocity_ += impulse * dt;
            }
        }
    }

    // Damped spring: the cursor injects force, while elasticity and damping
    // bring the tree back toward its resting angle without abrupt snapping.
    constexpr float SPRING = 11.5f;
    constexpr float DAMPING = 1.85f;
    const float acceleration =
        -SPRING * swayAngle_ - DAMPING * swayVelocity_;
    swayVelocity_ += acceleration * dt;
    swayAngle_ += swayVelocity_ * dt;

    // Keep the crown inside the desktop. Near an edge the tree may lean
    // much farther toward the screen center than toward the outer edge.
    const float edgeBias =
        (static_cast<float>(std::clamp(xPosition, 0, 100)) - 50.0f) / 50.0f;
    const float baseAngle =
        (50.0f - static_cast<float>(std::clamp(xPosition, 0, 100))) *
        0.3f * (PI / 180.0f);
    const float maxTotalPositive =
        0.82f - 0.70f * std::max(0.0f, edgeBias);
    const float minTotalNegative =
        -0.82f + 0.70f * std::max(0.0f, -edgeBias);
    const float maxSway = maxTotalPositive - baseAngle;
    const float minSway = minTotalNegative - baseAngle;

    if (swayAngle_ > maxSway)
    {
        swayAngle_ = maxSway;
        swayVelocity_ = std::min(0.0f, swayVelocity_);
    }
    else if (swayAngle_ < minSway)
    {
        swayAngle_ = minSway;
        swayVelocity_ = std::max(0.0f, swayVelocity_);
    }

    // Snow is stored per individual needle, not per thick branch. This makes
    // deposits appear on the fine spruce sprays and lets each spray shed its
    // own snow when the trunk starts oscillating.
    if (needleSnowLoads_.size() != needles_.size())
        needleSnowLoads_.assign(needles_.size(), 0.0f);

    const float snowfallIntensity =
        static_cast<float>(std::clamp(snowAmount, 0, 500)) / 500.0f;
    const float accumulationRate = 0.019f *
        std::pow(snowfallIntensity, 0.72f);

    if (snowfallEnabled && snowfallIntensity > 0.0f)
    {
        const float rotationDegrees =
            (50.0f - static_cast<float>(std::clamp(xPosition, 0, 100))) * 0.3f;
        const float baseRotation = rotationDegrees * (PI / 180.0f) +
            std::sin(animationTime_ * 0.72f) * 0.012f;

        for (std::size_t i = 0; i < needles_.size(); ++i)
        {
            const Needle& needle = needles_[i];
            // Determine the side after the tree's current lean, so the
            // correction follows what the user sees rather than local axes.
            const float heightT = std::clamp(-needle.y / 850.0f, 0.0f, 1.0f);
            const float angle = baseRotation +
                swayAngle_ * std::pow(heightT, 1.28f);
            const float projectedX =
                needle.x * std::cos(angle) - needle.y * std::sin(angle);
            // The right side deliberately catches snow faster to compensate
            // for the previous visible left-heavy accumulation.
            const float sideFactor = projectedX < 0.0f ? 0.88f : 1.24f;
            const float upwardness = std::clamp(
                0.68f - 0.32f * std::sin(needle.angle), 0.34f, 1.0f);
            const float variation = 0.82f +
                0.18f * static_cast<float>((i * 37u) % 101u) / 100.0f;
            needleSnowLoads_[i] = std::min(2.0f,
                needleSnowLoads_[i] + dt * accumulationRate *
                sideFactor * upwardness * variation);
        }
    }
    else
    {
        // A very slow melt when snowfall is disabled; accumulated snow does
        // not disappear abruptly just because the user pauses the snowfall.
        for (float& load : needleSnowLoads_)
            load = std::max(0.0f, load - dt * 0.00030f);
    }

    // Strong trunk motion shakes loose snow. A small burst of local-space
    // particles makes the shedding visible instead of merely fading patches.
    const float shakeStrength = std::clamp(
        (std::abs(swayVelocity_) - 0.28f) / 2.2f +
        std::max(0.0f, std::abs(swayAngle_) - 0.30f) * 0.75f,
        0.0f, 1.0f);

    if (shakeStrength > 0.035f)
    {
        // All loaded needles lose some snow under a strong oscillation;
        // selected deposits additionally become visible falling particles.
        const float globalShedding = dt * shakeStrength * 0.95f;
        for (float& load : needleSnowLoads_)
            load = std::max(0.0f, load - globalShedding);

        snowSheddingTimer_ += dt;
        while (snowSheddingTimer_ >= 0.075f)
        {
            snowSheddingTimer_ -= 0.075f;
            int spawned = 0;
            const float pushDirection = (swayVelocity_ >= 0.0f) ? 1.0f : -1.0f;

            // Sample the foliage at a stable interval to keep CPU and particle
            // counts bounded even when the tree contains thousands of needles.
            const std::size_t offset = static_cast<std::size_t>(NextRandom() % 17u);
            for (std::size_t i = offset; i < needles_.size() && spawned < 14; i += 29)
            {
                float& load = needleSnowLoads_[i];
                if (load < 0.22f)
                    continue;

                const Needle& needle = needles_[i];
                if (needle.branchIndex < 40 ||
                    needle.branchIndex >= branches_.size() ||
                    branches_[needle.branchIndex].level == 0 ||
                    branches_[needle.branchIndex].level == 4)
                    continue;

                const float along = 0.48f + Random01() * 0.42f;
                SnowParticle particle{};
                particle.x = needle.x + std::cos(needle.angle) *
                             needle.length * along;
                particle.y = needle.y + std::sin(needle.angle) *
                             needle.length * along - 1.0f;
                particle.velocityX = pushDirection *
                    (18.0f + Random01() * 54.0f) +
                    (Random01() - 0.5f) * 42.0f;
                particle.velocityY = -12.0f - Random01() * 42.0f;
                particle.life = 0.80f + Random01() * 0.90f;
                particle.maxLife = particle.life;
                particle.size = 1.45f + Random01() * 1.8f;
                snowParticles_.push_back(particle);

                load = std::max(0.0f, load -
                    (0.18f + 0.30f * shakeStrength));
                ++spawned;
            }
        }
    }
    else
    {
        snowSheddingTimer_ = std::min(snowSheddingTimer_, 0.075f);
    }

    constexpr std::size_t MAX_SNOW_PARTICLES = 260;
    if (snowParticles_.size() > MAX_SNOW_PARTICLES)
    {
        snowParticles_.erase(snowParticles_.begin(),
            snowParticles_.begin() + static_cast<std::ptrdiff_t>(
                snowParticles_.size() - MAX_SNOW_PARTICLES));
    }

    for (SnowParticle& particle : snowParticles_)
    {
        particle.velocityY += 185.0f * dt;
        particle.velocityX *= std::pow(0.985f, dt * 60.0f);
        particle.x += particle.velocityX * dt;
        particle.y += particle.velocityY * dt;
        particle.life -= dt;
    }
    snowParticles_.erase(
        std::remove_if(snowParticles_.begin(), snowParticles_.end(),
            [](const SnowParticle& particle) { return particle.life <= 0.0f; }),
        snowParticles_.end());
}

bool TreeSystem::IsInitialized() const
{
    return !branches_.empty() && !needles_.empty();
}

unsigned int TreeSystem::NextRandom()
{
    randomState_ = randomState_ * 1664525u + 1013904223u;
    return randomState_;
}

float TreeSystem::Random01()
{
    return static_cast<float>((NextRandom() >> 8) & 0x00FFFFFFu) /
           static_cast<float>(0x01000000u);
}

void TreeSystem::BuildModel()
{
    branches_.clear();
    needles_.clear();
    randomState_ = 0xC0FFEEu;

    // Trunk skeleton, split into segments for later bending. The lower
    // continuation extends beyond the bottom of the desktop so the trunk
    // appears to grow naturally behind the taskbar instead of ending abruptly.
    constexpr int TRUNK_SEGMENTS = 40;
    constexpr float TRUNK_BOTTOM = 220.0f;
    constexpr float TRUNK_TOP = -680.0f;
    for (int i = 0; i < TRUNK_SEGMENTS; ++i)
    {
        const float a = static_cast<float>(i) / TRUNK_SEGMENTS;
        const float b = static_cast<float>(i + 1) / TRUNK_SEGMENTS;
        const float y0 = TRUNK_BOTTOM + (TRUNK_TOP - TRUNK_BOTTOM) * a;
        const float y1 = TRUNK_BOTTOM + (TRUNK_TOP - TRUNK_BOTTOM) * b;
        const float taper = std::clamp((y0 - TRUNK_TOP) /
                                       (TRUNK_BOTTOM - TRUNK_TOP), 0.0f, 1.0f);
        const float sway0 = std::sin(a * 2.2f) * 3.2f +
                            std::sin(a * 5.1f) * 0.9f;
        const float sway1 = std::sin(b * 2.2f) * 3.2f +
                            std::sin(b * 5.1f) * 0.9f;
        const float thickness = 32.0f - taper * 24.0f;
        AddBranch(-1, sway0, y0, sway1, y1, thickness, 0);
    }

    // A slender central leader extends above the highest foliage tier.
    // Small upward sprays break the blunt, flat-looking crown.
    // The top leader is deliberately kept bare at its terminal section:
    // this narrow upright shoot will later serve as the star mount.
    AddBranch(-1, 0.0f, -665.0f, 0.0f, -735.0f, 5.2f, 4);
    AddBranch(-1, 0.0f, -735.0f, -0.8f, -795.0f, 3.8f, 4);
    AddBranch(-1, -0.8f, -795.0f, 0.0f, -850.0f, 3.6f, 4);

    // Main boughs: uneven tier spacing and different left/right lengths
    // make the outline less geometrically perfect.
    constexpr int TIERS = 19;
    for (int tier = 0; tier < TIERS; ++tier)
    {
        const float t = (static_cast<float>(tier) + 0.25f +
                         (Random01() - 0.5f) * 0.32f) / TIERS;
        const float y = -735.0f * t + (Random01() - 0.5f) * 11.0f;
        const float baseSpan = std::pow(1.0f - t, 1.48f) * 238.0f + 1.5f;

        for (int side : {-1, 1})
        {
            // Each side grows independently: some boughs are long and
            // horizontal, others droop or turn upward at their tips.
            const float sideScale = 0.72f + Random01() * 0.58f;
            const float asymmetry = (Random01() - 0.5f) * (8.0f + 19.0f * (1.0f - t));
            const float endX = static_cast<float>(side) *
                               baseSpan * sideScale + asymmetry;
            const float droop = (2.0f + (1.0f - t) * 23.0f) *
                                (0.45f + Random01() * 0.95f);
            const float endY = y + droop + (Random01() - 0.5f) * 17.0f;
            const float thickness = 10.5f * (1.0f - t) + 1.8f;

            const std::size_t mainIndex = branches_.size();
            AddBranch(-1, 0.0f, y, endX, endY, thickness, 1);

            for (int j = 0; j < 7; ++j)
            {
                const float u = 0.10f + static_cast<float>(j) * 0.125f;
                const float bx = endX * u;
                const float by = y + (endY - y) * u;
                const float remaining = 1.0f - u;
                const float twigLength = (42.0f + remaining * 58.0f) *
                                         (0.72f + Random01() * 0.70f);
                const float twigX = bx + static_cast<float>(side) *
                    twigLength * (0.42f + Random01() * 0.68f);
                const float twigY = by - twigLength *
                    (0.12f + Random01() * 0.72f);
                const std::size_t secondaryIndex = branches_.size();
                AddBranch(static_cast<int>(mainIndex), bx, by, twigX, twigY,
                          std::max(1.4f, thickness * 0.58f), 2);

                for (int k = 0; k < 4; ++k)
                {
                    const float v = 0.16f + static_cast<float>(k) * 0.21f;
                    const float sx = bx + (twigX - bx) * v;
                    const float sy = by + (twigY - by) * v;
                    const float fineLength = 15.0f + Random01() * 23.0f;
                    const float outward = static_cast<float>(side) *
                                          (0.45f + Random01() * 0.45f);
                    AddBranch(static_cast<int>(secondaryIndex), sx, sy,
                              sx + fineLength * outward,
                              sy - fineLength * (0.18f + Random01() * 0.85f),
                              0.85f + Random01() * 0.85f, 3);
                }
            }
        }
    }

    for (std::size_t i = TRUNK_SEGMENTS; i < branches_.size(); ++i)
    {
        if (branches_[i].level != 4)
            AddFoliageForBranch(i);
    }

    // Short upper boughs form a fuller transition into the pointed top.
    // They overlap the terminal sprays so the leader is not left exposed.
    for (int tier = 0; tier < 5; ++tier)
    {
        const float t = static_cast<float>(tier) / 4.0f;
        const float y = -625.0f - t * 145.0f;
        const float span = 68.0f * std::pow(1.0f - t, 1.15f) + 10.0f;

        for (int side : {-1, 1})
        {
            const float asymmetry = (Random01() - 0.5f) * 9.0f;
            const float endX = static_cast<float>(side) *
                span * (0.82f + Random01() * 0.32f) + asymmetry;
            const float endY = y + 5.0f + Random01() * 8.0f;
            const std::size_t index = branches_.size();
            AddBranch(-1, 0.0f, y, endX, endY,
                      2.8f - t * 1.1f, 1);
            AddFoliageForBranch(index);
        }
    }

    // Inner foliage closes only the central gaps; it is intentionally sparse.
    AddCoreFoliage();

    // Crown sprays wrap the leader in a narrow, progressively tapered tuft.
    // The final few model units remain clear for a future star socket.
    constexpr int CROWN_LEVELS = 22;
    for (int level = 0; level < CROWN_LEVELS; ++level)
    {
        const float t = static_cast<float>(level) /
                        static_cast<float>(CROWN_LEVELS - 1);
        const float y = -600.0f - t * 245.0f;
        // Overlapping short sprays fill the central leader while tapering
        // gradually into a soft, leafy point.
        const float radius = 49.0f * std::pow(1.0f - t, 1.38f) + 2.0f;
        const int sprays = std::max(4, 12 - level / 3);

        for (int i = 0; i < sprays; ++i)
        {
            const float around = (2.0f * PI * static_cast<float>(i) /
                                  static_cast<float>(sprays)) +
                                 (Random01() - 0.5f) * 0.28f;
            Needle n{};
            n.x = std::cos(around) * radius * (0.62f + Random01() * 0.28f);
            n.y = y + std::sin(around) * radius * 0.14f;
            const float sideLean = std::copysign(
                0.28f + Random01() * 0.36f, n.x == 0.0f ? 1.0f : n.x);
            n.angle = -PI * 0.5f + sideLean +
                      (Random01() - 0.5f) * 0.18f;
            n.length = (34.0f * std::pow(1.0f - t, 0.62f) + 5.5f) *
                       (0.84f + Random01() * 0.32f);
            n.width = 1.15f + Random01() * 0.55f;
            n.green = static_cast<std::uint8_t>(Random01() * 5.0f);
            n.shade = static_cast<std::uint8_t>(Random01() * 16.0f);
            n.branchIndex = 0;
            needles_.push_back(n);
        }
    }

    // Fill the upper crown with layered sprays. This bridges the gap
    // between the broad upper boughs and the narrow terminal leader.
    for (int tier = 0; tier < 5; ++tier)
    {
        const float t = static_cast<float>(tier) / 4.0f;
        const float y = -650.0f - t * 170.0f;
        const float radius = 43.0f * std::pow(1.0f - t, 1.15f) + 7.0f;
        const int sprays = 20 - tier * 2;

        for (int i = 0; i < sprays; ++i)
        {
            const float around = 2.0f * PI * static_cast<float>(i) /
                                 static_cast<float>(sprays) +
                                 (Random01() - 0.5f) * 0.30f;
            for (int layer = 0; layer < 2; ++layer)
            {
                Needle n{};
                const float radial = radius *
                    (0.62f + Random01() * 0.48f);
                n.x = std::cos(around) * radial;
                n.y = y + std::sin(around) * radial * 0.22f +
                      (Random01() - 0.5f) * 8.0f;
                const float side = std::copysign(
                    1.0f, n.x == 0.0f ? 1.0f : n.x);
                n.angle = -PI * 0.5f + side *
                    (0.25f + Random01() * 0.60f) +
                    (Random01() - 0.5f) * 0.28f;
                n.length = (tier == 4 ? 15.0f : 23.0f) +
                           Random01() * (tier == 4 ? 8.0f : 13.0f);
                n.width = 1.25f + Random01() * 0.75f;
                n.green = static_cast<std::uint8_t>(Random01() * 8.0f);
                n.shade = static_cast<std::uint8_t>(Random01() * 24.0f);
                n.branchIndex = 0;
                needles_.push_back(n);
            }
        }
    }

    // A compact but bushy terminal tuft hides the bare leader and gives
    // the spruce a natural pointed finish instead of a thin exposed spike.
    for (int layer = 0; layer < 4; ++layer)
    {
        const float layerY = -792.0f - static_cast<float>(layer) * 12.0f;
        const float layerRadius = 18.0f - static_cast<float>(layer) * 3.2f;
        const int sprays = 16 - layer * 2;

        for (int i = 0; i < sprays; ++i)
        {
            const float around = 2.0f * PI * static_cast<float>(i) /
                                 static_cast<float>(sprays) +
                                 (Random01() - 0.5f) * 0.24f;
            Needle tip{};
            tip.x = std::cos(around) * layerRadius *
                    (0.72f + Random01() * 0.32f);
            tip.y = layerY + std::sin(around) * 2.8f;
            const float side = std::copysign(
                1.0f, tip.x == 0.0f ? 1.0f : tip.x);
            tip.angle = -PI * 0.5f + side * (0.32f + Random01() * 0.58f) +
                        (Random01() - 0.5f) * 0.28f;
            tip.length = 15.0f - layer * 1.5f + Random01() * 6.0f;
            tip.width = 1.25f + Random01() * 0.65f;
            tip.green = static_cast<std::uint8_t>(Random01() * 5.0f);
            tip.shade = static_cast<std::uint8_t>(Random01() * 14.0f);
            tip.branchIndex = 0;
            needles_.push_back(tip);
        }
    }

}

void TreeSystem::AddBranch(int parentIndex, float sx, float sy, float ex,
                           float ey, float thickness, std::uint8_t level)
{
    Branch b{};
    b.parentIndex = parentIndex;
    b.startX = sx; b.startY = sy;
    b.endX = ex; b.endY = ey;
    b.length = std::sqrt((ex - sx) * (ex - sx) + (ey - sy) * (ey - sy));
    b.angle = std::atan2(ey - sy, ex - sx);
    b.thickness = thickness;
    b.level = level;
    branches_.push_back(b);
}

void TreeSystem::AddFoliageForBranch(std::size_t branchIndex)
{
    const Branch& b = branches_[branchIndex];
    if (b.length < 3.0f)
        return;

    const float dx = b.endX - b.startX;
    const float dy = b.endY - b.startY;
    const float normal = b.angle + PI * 0.5f;
    const int samples = std::max(3, static_cast<int>(b.length / 4.2f));
    const int perSample = b.level == 1 ? 4 : (b.level == 2 ? 3 : 2);

    for (int i = 0; i <= samples; ++i)
    {
        const float t = static_cast<float>(i) / samples;
        const float cx = b.startX + dx * t;
        const float cy = b.startY + dy * t;

        for (int n = 0; n < perSample; ++n)
        {
            Needle needle{};
            const float side = (n % 2 == 0) ? -1.0f : 1.0f;
            const float radialOffset = 2.0f + Random01() * 9.0f;
            const float alongOffset = (Random01() - 0.5f) * 5.0f;
            needle.x = cx + std::cos(normal) * side * radialOffset +
                       std::cos(b.angle) * alongOffset;
            needle.y = cy + std::sin(normal) * side * radialOffset +
                       std::sin(b.angle) * alongOffset;
            const bool isLeader = b.level == 1 && b.startY < -600.0f &&
                                  std::abs(b.endX - b.startX) < 8.0f;
            if (isLeader)
            {
                // The terminal leader and its sprays point upward, creating
                // a visible sharp apex rather than a clipped-looking crown.
                needle.angle = -PI * 0.5f +
                               (Random01() - 0.5f) * 0.75f;
            }
            else
            {
                needle.angle = normal + side * (0.30f + Random01() * 0.95f) +
                               (Random01() - 0.5f) * 0.95f;
                if (needle.angle > 0.0f && needle.angle < PI)
                    needle.angle -= 0.35f;
            }
            needle.length = (isLeader ? 25.0f :
                             (b.level == 1 ? 22.0f :
                              (b.level == 2 ? 19.0f : 16.0f))) +
                            Random01() * (isLeader ? 16.0f :
                                          (b.level == 3 ? 13.0f : 17.0f));
            if (!isLeader)
            {
                // Shorten foliage progressively toward the crown so upper
                // tiers converge into a point instead of making a flat cap.
                const float crownFactor = std::clamp(
                    (b.startY + 760.0f) / 250.0f, 0.18f, 1.0f);
                needle.length *= crownFactor;
            }
            needle.width = 1.35f + Random01() * 1.1f;
            needle.green = static_cast<std::uint8_t>(Random01() * 8.0f);
            needle.shade = static_cast<std::uint8_t>(Random01() * 30.0f);
            needle.branchIndex = static_cast<std::uint16_t>(
                std::min<std::size_t>(branchIndex, 65535));
            needles_.push_back(needle);
        }
    }
}

void TreeSystem::AddCoreFoliage()
{
    // Spruce has dense overlapping inner sprays. These short needles form
    // the front-facing volume around the trunk instead of leaving a hollow
    // triangular frame. They are attached to trunk segments for later motion.
    constexpr float TOP = -785.0f;
    constexpr float BOTTOM = -18.0f;
    constexpr float STEP = 12.0f;

    for (float y = TOP; y <= BOTTOM; y += STEP)
    {
        const float crownT = std::clamp(1.0f - (std::abs(y) / 850.0f), 0.0f, 1.0f);
        const float localRadius = 7.0f + crownT * 29.0f;

        for (int i = 0; i < 5; ++i)
        {
            Needle n{};
            const float angle = Random01() * 6.28318530718f;
            const float radius = localRadius * (0.18f + Random01() * 1.12f);

            n.x = std::cos(angle) * radius + (Random01() - 0.5f) * 13.0f;
            n.y = y + std::sin(angle) * radius * 0.55f;
            n.angle = -1.55f + Random01() * 3.1f;
            n.length = 15.0f + Random01() * 18.0f;
            n.width = 1.3f + Random01() * 1.0f;
            n.green = static_cast<std::uint8_t>(Random01() * 8.0f);
            n.shade = static_cast<std::uint8_t>(Random01() * 34.0f);
            n.branchIndex = static_cast<std::uint16_t>(
                std::min<std::size_t>(
                    static_cast<std::size_t>(
                        std::clamp((-y / 520.0f) * 17.0f, 0.0f, 17.0f)),
                    17));
            needles_.push_back(n);
        }
    }
}

void TreeSystem::DrawPixel(std::uint8_t* pixels, int width, int height,
                           int x, int y, std::uint8_t r, std::uint8_t g,
                           std::uint8_t b, std::uint8_t a) const
{
    if (x < 0 || y < 0 || x >= width || y >= height || a == 0)
        return;

    const std::size_t i =
        (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
         static_cast<std::size_t>(x)) * 4u;
    const unsigned int inv = 255u - a;

    // Premultiplied BGRA source-over, compatible with layered-window alpha.
    pixels[i + 0] = static_cast<std::uint8_t>(
        (static_cast<unsigned int>(b) * a +
         static_cast<unsigned int>(pixels[i + 0]) * inv) / 255u);
    pixels[i + 1] = static_cast<std::uint8_t>(
        (static_cast<unsigned int>(g) * a +
         static_cast<unsigned int>(pixels[i + 1]) * inv) / 255u);
    pixels[i + 2] = static_cast<std::uint8_t>(
        (static_cast<unsigned int>(r) * a +
         static_cast<unsigned int>(pixels[i + 2]) * inv) / 255u);
    pixels[i + 3] = static_cast<std::uint8_t>(
        a + (static_cast<unsigned int>(pixels[i + 3]) * inv) / 255u);
}

void TreeSystem::DrawLine(std::uint8_t* pixels, int width, int height,
                          float x0, float y0, float x1, float y1,
                          float thickness, std::uint8_t r, std::uint8_t g,
                          std::uint8_t b, std::uint8_t a) const
{
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const int steps = std::max(1, static_cast<int>(
        std::max(std::abs(dx), std::abs(dy))));
    const int radius = std::max(0, static_cast<int>(thickness * 0.5f));

    for (int i = 0; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / steps;
        const int cx = static_cast<int>(std::lround(x0 + dx * t));
        const int cy = static_cast<int>(std::lround(y0 + dy * t));
        for (int oy = -radius; oy <= radius; ++oy)
            for (int ox = -radius; ox <= radius; ++ox)
                if (ox * ox + oy * oy <= radius * radius + 1)
                    DrawPixel(pixels, width, height, cx + ox, cy + oy,
                              r, g, b, a);
    }
}

void TreeSystem::DrawNeedle(std::uint8_t* pixels, int width, int height,
                            const Needle& needle, float originX,
                            float originY, float opacity,
                            float rotationRadians, float swayAngle,
                            float renderScale) const
{
    const float localHeight = std::clamp(-needle.y / 850.0f, 0.0f, 1.0f);
    const float flex = swayAngle * std::pow(localHeight, 1.28f);
    const float angle = rotationRadians + flex;
    const float cRot = std::cos(angle);
    const float sRot = std::sin(angle);

    const float localX0 = needle.x * renderScale;
    const float localY0 = needle.y * renderScale;
    const float localX1 = localX0 +
        std::cos(needle.angle) * needle.length * renderScale;
    const float localY1 = localY0 +
        std::sin(needle.angle) * needle.length * renderScale;

    const float x0 = originX + localX0 * cRot - localY0 * sRot;
    const float y0 = originY + localX0 * sRot + localY0 * cRot;
    const float x1 = originX + localX1 * cRot - localY1 * sRot;
    const float y1 = originY + localX1 * sRot + localY1 * cRot;
    const RGB c = NeedleColor(needle.green);
    const int shade = static_cast<int>(needle.shade);
    const auto adjust = [shade](std::uint8_t v) -> std::uint8_t {
        return static_cast<std::uint8_t>(std::clamp(
            static_cast<int>(v) + shade - 12, 0, 255));
    };
    const auto alpha = static_cast<std::uint8_t>(
        std::clamp(opacity, 0.0f, 1.0f) * 235.0f);

    DrawLine(pixels, width, height, x0, y0, x1, y1,
             std::max(1.0f, needle.width * renderScale),
             adjust(c.r), adjust(c.g), adjust(c.b), alpha);
}

void TreeSystem::Render(std::uint8_t* pixels, int screenWidth,
                        int screenHeight, float opacity, int xPosition,
                        int sizePercent, bool showDecorations,
                        bool showGarland) const
{
    if (!pixels || !IsInitialized() || screenWidth <= 0 || screenHeight <= 0)
        return;

    const int position = std::clamp(xPosition, 0, 100);
    const float sizeMultiplier =
        static_cast<float>(std::clamp(sizePercent, 50, 150)) / 100.0f;
    const float renderScale = treeScale_ * sizeMultiplier;
    const float scaledTreeWidth = treeWidth_ * sizeMultiplier;
    const float sideMargin = scaledTreeWidth * 0.56f + 18.0f;
    const float usableWidth = std::max(
        1.0f, static_cast<float>(screenWidth) - sideMargin * 2.0f);

    // The base slides between safe left/right margins. The default 100
    // anchors the tree to the right, matching the original placement.
    const float originX = sideMargin +
        usableWidth * (static_cast<float>(position) / 100.0f);
    const float originY = static_cast<float>(screenHeight) - 112.0f;

    // Lean toward the center: at the left edge the crown leans right,
    // at the right edge it leans left. The trunk base remains anchored.
    const float rotationDegrees =
        (50.0f - static_cast<float>(position)) * 0.3f;
    const float idleSwayRadians =
        std::sin(animationTime_ * 0.72f) * 0.012f;
    const float rotationRadians =
        rotationDegrees * (PI / 180.0f) + idleSwayRadians;
    const float alpha = std::clamp(opacity, 0.0f, 1.0f);

    const auto transform = [&](float localX, float localY)
    {
        const float heightFactor =
            std::pow(std::clamp(-localY / 850.0f, 0.0f, 1.0f), 1.28f);
        const float angle = rotationRadians + swayAngle_ * heightFactor;
        const float c = std::cos(angle);
        const float sn = std::sin(angle);
        const float x = localX * renderScale;
        const float y = localY * renderScale;
        return std::pair<float, float>{
            originX + x * c - y * sn,
            originY + x * sn + y * c
        };
    };

    const auto drawOrb = [&](float localX, float localY, float radius,
                             std::uint8_t red, std::uint8_t green,
                             std::uint8_t blue)
    {
        const auto [cx, cy] = transform(localX, localY);
        const int r = std::max(2, static_cast<int>(
            std::lround(radius * sizeMultiplier)));
        const int centerX = static_cast<int>(std::lround(cx));
        const int centerY = static_cast<int>(std::lround(cy));

        for (int oy = -r; oy <= r; ++oy)
        {
            for (int ox = -r; ox <= r; ++ox)
            {
                const int d2 = ox * ox + oy * oy;
                if (d2 > r * r)
                    continue;

                const float light = 0.72f +
                    0.28f * std::max(0.0f,
                        1.0f - std::sqrt(static_cast<float>(d2)) / r);
                DrawPixel(pixels, screenWidth, screenHeight,
                    centerX + ox, centerY + oy,
                    static_cast<std::uint8_t>(std::clamp(red * light, 0.0f, 255.0f)),
                    static_cast<std::uint8_t>(std::clamp(green * light, 0.0f, 255.0f)),
                    static_cast<std::uint8_t>(std::clamp(blue * light, 0.0f, 255.0f)),
                    static_cast<std::uint8_t>(alpha * 245.0f));
            }
        }

        DrawPixel(pixels, screenWidth, screenHeight,
                  centerX - r / 3, centerY - r / 3,
                  255, 245, 220, static_cast<std::uint8_t>(alpha * 190.0f));
    };

    // The string is rendered in two depth passes. The rear half is drawn
    // before branches/needles and therefore disappears naturally behind
    // the foliage; the front half is drawn afterwards.
    const auto drawGarlandPass = [&](bool frontSide)
    {
        constexpr int SEGMENTS = 1680;
        constexpr int BULB_INTERVAL = 56;
        float previousX = 0.0f;
        float previousY = 0.0f;
        float previousAngle = 0.0f;
        bool havePrevious = false;

        for (int i = 0; i <= SEGMENTS; ++i)
        {
            const float t = static_cast<float>(i) / SEGMENTS;

            // Uneven pitch and a gently wandering phase keep the string
            // from looking like a mathematically perfect sine wave.
            const float phase =
                2.0f * PI * (5.15f * t
                    + 0.13f * std::sin(2.0f * PI * 1.25f * t)
                    + 0.045f * std::sin(2.0f * PI * 3.25f * t));
            const float radiusBase = std::pow(t, 1.13f) * 222.0f;
            const float radius = radiusBase *
                (0.94f + 0.045f * std::sin(phase * 0.61f + 0.4f)
                        + 0.018f * std::sin(phase * 1.73f));
            // The cable droops between branch tiers and does not form
            // identical horizontal bands around the whole crown.
            const float y = -828.0f + t * 798.0f
                + 13.0f * std::sin(phase * 0.50f + 0.8f)
                + 5.0f * std::sin(phase * 1.37f + 0.25f)
                + 10.0f * std::sin(2.0f * PI * 1.7f * t);
            const float x = radius *
                (std::sin(phase) * 0.82f +
                 std::cos(phase * 0.53f + 0.7f) * 0.075f);
            const bool isFront = std::cos(phase) >= 0.0f;

            if (havePrevious && isFront == frontSide)
            {
                const auto [x0, y0] = transform(previousX, previousY);
                const auto [x1, y1] = transform(x, y);
                DrawLine(pixels, screenWidth, screenHeight,
                         x0, y0, x1, y1,
                         std::max(1.0f, 1.05f * sizeMultiplier),
                         174, 133, 65,
                         static_cast<std::uint8_t>(alpha *
                             (frontSide ? 205.0f : 125.0f)));
            }

            if (i % BULB_INTERVAL == 0 && i < SEGMENTS &&
                isFront == frontSide)
            {
                static constexpr std::uint8_t bulbColors[][3] = {
                    {255, 66, 52}, {255, 205, 76}, {76, 151, 255},
                    {100, 235, 132}, {239, 112, 245}
                };
                const int color = (i / BULB_INTERVAL) % 5;
                drawOrb(x, y, 3.0f,
                        bulbColors[color][0],
                        bulbColors[color][1],
                        bulbColors[color][2]);
            }

            previousX = x;
            previousY = y;
            previousAngle = phase;
            havePrevious = true;
            (void)previousAngle;
        }
    };

    if (showGarland)
        drawGarlandPass(false); // rear side: behind the tree
    // Branch skeleton is deliberately darker than the needles, giving the
    // foliage visible depth and preventing a flat triangular silhouette.
    for (const Branch& b : branches_)
    {
        if (b.level == 0 || b.level == 4)
            continue;

        const auto [sx, sy] = transform(b.startX, b.startY);
        const auto [ex, ey] = transform(b.endX, b.endY);
        const int d = b.level == 1 ? 0 : (b.level == 2 ? 1 : 2);
        DrawLine(pixels, screenWidth, screenHeight, sx, sy, ex, ey,
                 b.thickness * renderScale,
                 static_cast<std::uint8_t>(12 + d * 3),
                 static_cast<std::uint8_t>(39 + d * 8),
                 static_cast<std::uint8_t>(25 + d * 4),
                 static_cast<std::uint8_t>(alpha * 245.0f));
    }

    // Bark with a subtle lighter edge.
    for (const Branch& b : branches_)
    {
        if (b.level != 0)
            continue;

        const auto [sx, sy] = transform(b.startX, b.startY);
        const auto [ex, ey] = transform(b.endX, b.endY);
        const auto [sxHighlight, syHighlight] =
            transform(b.startX - 1.0f, b.startY);
        const auto [exHighlight, eyHighlight] =
            transform(b.endX - 1.0f, b.endY);

        DrawLine(pixels, screenWidth, screenHeight, sx, sy, ex, ey,
                 b.thickness * renderScale, 67, 43, 29,
                 static_cast<std::uint8_t>(alpha * 235.0f));
        // A narrow, subdued bark grain replaces the bright pipe-like edge.
        DrawLine(pixels, screenWidth, screenHeight,
                 sxHighlight, syHighlight, exHighlight, eyHighlight,
                 std::max(0.7f, b.thickness * 0.075f * renderScale),
                 112, 76, 48, static_cast<std::uint8_t>(alpha * 75.0f));
    }

    for (const Needle& n : needles_)
        DrawNeedle(pixels, screenWidth, screenHeight, n,
                   originX, originY, alpha, rotationRadians,
                   swayAngle_, renderScale);

    // Snow caps are attached to individual needles. Each deposit is an
    // elongated, softly rounded mound aligned with its needle, rather than a
    // one-pixel line painted along the parent branch.
    const auto drawNeedleSnow = [&](const Needle& needle, float load)
    {
        // Ignore the synthetic inner-fill/crown needles: deposits belong to
        // real branch-attached foliage, where they read as snow on twigs.
        if (needle.branchIndex < 40 ||
            needle.branchIndex >= branches_.size() ||
            branches_[needle.branchIndex].level == 0 ||
            branches_[needle.branchIndex].level == 4 ||
            load < 0.075f)
            return;

        const float along = 0.46f + 0.12f * std::min(load, 2.0f);
        const float localX = needle.x +
            std::cos(needle.angle) * needle.length * along;
        const float localY = needle.y +
            std::sin(needle.angle) * needle.length * along -
            (1.0f + load * 1.35f);
        const auto [cx, cy] = transform(localX, localY);

        const float localHeight = std::clamp(-localY / 850.0f, 0.0f, 1.0f);
        const float flex = swayAngle_ * std::pow(localHeight, 1.28f);
        const float angle = rotationRadians + flex + needle.angle;
        const float ca = std::cos(angle);
        const float sa = std::sin(angle);
        const float halfLength = (2.0f + load * 4.4f) * renderScale;
        const float halfWidth = (1.15f + load * 1.9f) * renderScale;
        const int extent = std::max(2, static_cast<int>(
            std::ceil(std::max(halfLength, halfWidth) + 1.0f)));
        const int centerX = static_cast<int>(std::lround(cx));
        const int centerY = static_cast<int>(std::lround(cy));
        const float opacityLoad = std::clamp(0.22f + load * 0.42f, 0.0f, 1.0f);

        for (int py = -extent; py <= extent; ++py)
        {
            for (int px = -extent; px <= extent; ++px)
            {
                // Rotate the pixel into the needle's local frame and fill an
                // ellipse with a slightly flattened underside.
                const float lx = (px * ca + py * sa) /
                                 std::max(0.01f, halfLength);
                const float ly = (-px * sa + py * ca) /
                                 std::max(0.01f, halfWidth);
                const float d2 = lx * lx + ly * ly;
                if (d2 > 1.0f || ly > 0.72f)
                    continue;

                const float edgeLight = 1.0f - 0.13f * std::sqrt(d2);
                DrawPixel(pixels, screenWidth, screenHeight,
                    centerX + px, centerY + py,
                    static_cast<std::uint8_t>(
                        std::clamp(239.0f * edgeLight, 0.0f, 255.0f)),
                    static_cast<std::uint8_t>(
                        std::clamp(246.0f * edgeLight, 0.0f, 255.0f)),
                    255,
                    static_cast<std::uint8_t>(
                        alpha * (90.0f + 125.0f * opacityLoad)));
            }
        }

        // Tiny highlight on the upper ridge makes the snow read as a mound.
        DrawPixel(pixels, screenWidth, screenHeight,
                  centerX - static_cast<int>(std::lround(ca * halfLength * 0.28f)),
                  centerY - static_cast<int>(std::lround(sa * halfLength * 0.28f)) - 1,
                  255, 255, 255,
                  static_cast<std::uint8_t>(alpha * 190.0f * opacityLoad));
    };

    // Visible coverage grows with the actual snow load: a light dusting at
    // first, then more individual sprays appear until the crown becomes
    // nearly white after a prolonged snowfall. Hash sampling avoids spatial
    // bias from the order in which left/right branches were generated.
    for (std::size_t i = 0; i < needles_.size(); ++i)
    {
        const float load = needleSnowLoads_[i];
        if (load < 0.075f)
            continue;
        const std::uint32_t hash =
            static_cast<std::uint32_t>(i) * 2654435761u;
        const std::uint32_t bucket = hash >> 28u;
        const std::uint32_t coverageBuckets =
            load < 0.45f ? 1u : (load < 1.05f ? 2u : 4u);
        if (bucket >= coverageBuckets)
            continue;
        drawNeedleSnow(needles_[i], load);
    }

    // Falling particles are emitted when a loaded spray is shaken loose.
    for (const SnowParticle& particle : snowParticles_)
    {
        const auto [x, y] = transform(particle.x, particle.y);
        const int cx = static_cast<int>(std::lround(x));
        const int cy = static_cast<int>(std::lround(y));
        const float fade = std::clamp(
            particle.life / std::max(0.01f, particle.maxLife), 0.0f, 1.0f);
        const int radius = std::max(1, static_cast<int>(
            std::lround(particle.size * renderScale)));
        for (int oy = -radius; oy <= radius; ++oy)
        {
            for (int ox = -radius; ox <= radius; ++ox)
            {
                if (ox * ox + oy * oy > radius * radius)
                    continue;
                DrawPixel(pixels, screenWidth, screenHeight,
                          cx + ox, cy + oy, 235, 246, 255,
                          static_cast<std::uint8_t>(alpha * 225.0f * fade));
            }
        }
    }

    // Sparse bright tips add a little natural highlight to the outer contour.
    for (std::size_t i = 0; i < branches_.size(); ++i)
    {
        const Branch& b = branches_[i];
        if (b.level != 3 || i % 3 != 0)
            continue;

        const auto [x, y] = transform(b.endX, b.endY);
        DrawPixel(pixels, screenWidth, screenHeight,
                  static_cast<int>(std::lround(x)),
                  static_cast<int>(std::lround(y)),
                  94, 151, 81, static_cast<std::uint8_t>(alpha * 145.0f));
    }



    // A five-point golden star is part of the tree decorations toggle.
    // It is centered over the terminal leader, with its lower point
    // overlapping the tip so it reads as mounted rather than floating.
    if (showDecorations)
    {
        constexpr float STAR_OUTER = 24.0f;
        constexpr float STAR_INNER = 10.5f;
        constexpr float STAR_Y = -862.0f;
        std::pair<float, float> points[10]{};

        for (int i = 0; i < 10; ++i)
        {
            const float angle = -PI * 0.5f +
                static_cast<float>(i) * PI / 5.0f;
            const float radius = (i % 2 == 0) ? STAR_OUTER : STAR_INNER;
            const auto [x, y] = transform(
                std::cos(angle) * radius,
                STAR_Y + std::sin(angle) * radius);
            points[i] = {x, y};
        }

        const auto [centerXf, centerYf] = transform(0.0f, STAR_Y);
        const int centerX = static_cast<int>(std::lround(centerXf));
        const int centerY = static_cast<int>(std::lround(centerYf));

        // Fill a fan of triangles from the center to the star outline.
        for (int i = 0; i < 10; ++i)
        {
            const auto [ax, ay] = points[i];
            const auto [bx, by] = points[(i + 1) % 10];
            const int minX = static_cast<int>(std::floor(
                std::min({centerXf, ax, bx})));
            const int maxX = static_cast<int>(std::ceil(
                std::max({centerXf, ax, bx})));
            const int minY = static_cast<int>(std::floor(
                std::min({centerYf, ay, by})));
            const int maxY = static_cast<int>(std::ceil(
                std::max({centerYf, ay, by})));
            const auto edge = [](float x0, float y0, float x1, float y1,
                                 float px, float py)
            {
                return (px - x0) * (y1 - y0) -
                       (py - y0) * (x1 - x0);
            };
            const float denom = edge(centerXf, centerYf, ax, ay, bx, by);
            if (std::abs(denom) < 0.001f)
                continue;

            for (int py = minY; py <= maxY; ++py)
            {
                for (int px = minX; px <= maxX; ++px)
                {
                    const float w1 = edge(ax, ay, bx, by,
                                          static_cast<float>(px),
                                          static_cast<float>(py)) / denom;
                    const float w2 = edge(bx, by, centerXf, centerYf,
                                          static_cast<float>(px),
                                          static_cast<float>(py)) / denom;
                    const float w3 = edge(centerXf, centerYf, ax, ay,
                                          static_cast<float>(px),
                                          static_cast<float>(py)) / denom;
                    if (w1 >= -0.001f && w2 >= -0.001f && w3 >= -0.001f)
                    {
                        DrawPixel(pixels, screenWidth, screenHeight, px, py,
                                  255, 190, 48,
                                  static_cast<std::uint8_t>(alpha * 255.0f));
                    }
                }
            }

            DrawLine(pixels, screenWidth, screenHeight,
                     ax, ay, bx, by, 1.35f * sizeMultiplier,
                     255, 226, 130,
                     static_cast<std::uint8_t>(alpha * 245.0f));
        }

        // A small warm highlight gives the star a metallic center.
        DrawPixel(pixels, screenWidth, screenHeight,
                  centerX - 2, centerY - 3, 255, 246, 190,
                  static_cast<std::uint8_t>(alpha * 255.0f));
    }

    // Front-facing segments and bulbs sit over the foliage, completing
    // the natural wrap without drawing the whole cable across the front.
    if (showGarland)
        drawGarlandPass(true);

    // Classic spherical ornaments, arranged irregularly on the outer boughs.
    if (showDecorations)
    {
        struct Ornament { float x, y, radius; std::uint8_t r, g, b; };
        static constexpr Ornament ornaments[] = {
            {-72,-635,5,205,32,42}, {64,-600,5,235,184,55},
            {-108,-545,6,205,32,42}, {91,-510,5,65,125,220},
            {-145,-455,6,235,184,55}, {132,-420,5,205,32,42},
            {-171,-355,6,65,125,220}, {156,-325,5,235,184,55},
            {-188,-250,6,205,32,42}, {178,-220,6,65,125,220},
            {-207,-145,6,235,184,55}, {194,-112,5,205,32,42},
            {-145,-70,5,65,125,220}, {118,-55,5,235,184,55},
            {-35,-390,5,205,32,42}, {42,-290,5,65,125,220},
            {-62,-185,5,235,184,55}, {57,-475,5,205,32,42},
            {-22,-95,5,65,125,220}, {25,-650,4,235,184,55}
        };

        for (const Ornament& ornament : ornaments)
            drawOrb(ornament.x, ornament.y, ornament.radius,
                    ornament.r, ornament.g, ornament.b);
    }
}
