#pragma once

#include <cstdint>
#include <vector>

using SurfaceId = std::uint64_t;

struct SurfaceInfo
{
    SurfaceId id = 0;

    int left = 0;
    int right = 0;
    int y = 0;

    bool visible = true;
};

class ISurfaceProvider
{
public:
    virtual ~ISurfaceProvider() = default;

    virtual void DetectSurfaces(
        std::vector<SurfaceInfo>& surfaces
    ) = 0;
};