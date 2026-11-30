#pragma once

#include "Settings.h"

#include <cstdint>
#include <string>
#include <vector>

struct PersistedState
{
    RenderSettings settings{};
    std::vector<std::uint8_t> garlandPath;
    std::vector<std::uint8_t> characterPixels;
};

class Persistence
{
public:
    static bool Load(PersistedState& state);
    static bool Save(const PersistedState& state);
    static std::wstring GetPath();
};
