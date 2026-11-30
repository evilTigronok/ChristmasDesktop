#pragma once

#include <cstdint>
#include <vector>

class SnowGroundSystem
{
public:
    SnowGroundSystem();

    void Initialize(
        int width,
        int height
    );

    void Update(
        float deltaTime
    );

    void Render(
        std::uint8_t* pixels
    );

private:
    int width_ = 0;
    int height_ = 0;

    std::vector<float> snowHeight_;

    float animationTime_ = 0.0f;
};