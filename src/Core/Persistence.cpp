
#include "Persistence.h"

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace
{
    constexpr std::uint32_t MAGIC = 0x31434453u; // SDC1
    constexpr std::uint32_t VERSION = 4u;

    template<typename T>
    bool WriteValue(std::ofstream& file, const T& value)
    {
        file.write(
            reinterpret_cast<const char*>(&value),
            static_cast<std::streamsize>(sizeof(T))
        );

        return file.good();
    }

    template<typename T>
    bool ReadValue(std::ifstream& file, T& value)
    {
        file.read(
            reinterpret_cast<char*>(&value),
            static_cast<std::streamsize>(sizeof(T))
        );

        return file.good();
    }

    bool WriteVector(
        std::ofstream& file,
        const std::vector<std::uint8_t>& data)
    {
        const std::uint32_t size =
            static_cast<std::uint32_t>(data.size());

        if (!WriteValue(file, size))
            return false;

        if (size != 0)
        {
            file.write(
                reinterpret_cast<const char*>(data.data()),
                static_cast<std::streamsize>(size)
            );
        }

        return file.good();
    }

    bool ReadVector(
        std::ifstream& file,
        std::vector<std::uint8_t>& data,
        std::uint32_t maxSize)
    {
        std::uint32_t size = 0;

        if (!ReadValue(file, size))
            return false;

        if (size > maxSize)
            return false;

        data.resize(size);

        if (size != 0)
        {
            file.read(
                reinterpret_cast<char*>(data.data()),
                static_cast<std::streamsize>(size)
            );
        }

        return file.good();
    }
}

std::filesystem::path Persistence::GetPath()
{
    std::filesystem::path directory;

#ifdef _WIN32

    wchar_t appData[MAX_PATH]{};

    if (SHGetFolderPathW(
        nullptr,
        CSIDL_APPDATA,
        nullptr,
        SHGFP_TYPE_CURRENT,
        appData) == S_OK)
    {
        directory = appData;
        directory /= L"ChristmasDesktop";
    }

#elif defined(__APPLE__)

    const char* home = std::getenv("HOME");

    if (home != nullptr && home[0] != '\0')
    {
        directory = home;
        directory /= "Library";
        directory /= "Application Support";
        directory /= "ChristmasDesktop";
    }

#elif defined(__linux__)

    const char* xdgDataHome =
        std::getenv("XDG_DATA_HOME");

    if (
        xdgDataHome != nullptr &&
        xdgDataHome[0] == '/')
    {
        directory = xdgDataHome;
    }
    else
    {
        const char* home = std::getenv("HOME");

        if (home != nullptr && home[0] != '\0')
        {
            directory = home;
            directory /= ".local";
            directory /= "share";
        }
    }

    if (!directory.empty())
        directory /= "ChristmasDesktop";

#endif

    if (directory.empty())
        return std::filesystem::path("state.dat");

    std::error_code error;

    std::filesystem::create_directories(
        directory,
        error
    );

    if (error)
        return std::filesystem::path("state.dat");

    return directory / "state.dat";
}

bool Persistence::Save(const PersistedState& state)
{
    const std::filesystem::path filePath = GetPath();

    std::filesystem::path tempPath = filePath;
    tempPath += ".tmp";

    std::ofstream file(
        tempPath,
        std::ios::binary |
        std::ios::trunc
    );

    if (!file)
        return false;

    if (!WriteValue(file, MAGIC) ||
        !WriteValue(file, VERSION))
    {
        return false;
    }

    const auto& s = state.settings;

    if (!WriteValue(file, s.snowAmount) ||
        !WriteValue(file, s.effectOpacity) ||
        !WriteValue(file, s.snowEnabled) ||
        !WriteValue(file, s.garlandEnabled) ||
        !WriteValue(file, s.snowGroundEnabled) ||
        !WriteValue(file, s.garlandMode) ||
        !WriteValue(file, s.garlandPalette) ||
        !WriteValue(file, s.garlandCreated) ||
        !WriteValue(file, s.characterEnabled) ||
        !WriteValue(file, s.characterCreated) ||
        !WriteValue(file, s.characterSpeed) ||
        !WriteValue(file, s.windDirectionDegrees) ||
        !WriteValue(file, s.windSpeed) ||
        !WriteValue(file, s.treeEnabled) ||
        !WriteValue(file, s.treeXPosition) ||
        !WriteValue(file, s.treeSizePercent) ||
        !WriteValue(file, s.treeDecorationsEnabled) ||
        !WriteValue(file, s.treeGarlandEnabled))
    {
        return false;
    }

    if (!WriteVector(file, state.garlandPath) ||
        !WriteVector(file, state.characterPixels))
    {
        return false;
    }

    file.flush();

    if (!file.good())
        return false;

    file.close();

    std::error_code error;

    std::filesystem::rename(
        tempPath,
        filePath,
        error
    );

    if (error)
    {
        std::filesystem::remove(filePath, error);
        error.clear();

        std::filesystem::rename(
            tempPath,
            filePath,
            error
        );
    }

    return !error;
}

bool Persistence::Load(PersistedState& state)
{
    const std::filesystem::path path = GetPath();

    std::ifstream file(
        path,
        std::ios::binary
    );

    if (!file)
        return false;

    std::uint32_t magic = 0;
    std::uint32_t version = 0;

    if (!ReadValue(file, magic) ||
        !ReadValue(file, version))
    {
        return false;
    }

    // Versions 1 and 2 remain readable; tree settings were added in v3.
    if (magic != MAGIC || version < 1u || version > VERSION)
        return false;

    auto& s = state.settings;

    // Version 1 had no wind fields; keep their neutral defaults.
    s.windDirectionDegrees = 0;
    s.windSpeed = 0;
    s.treeEnabled = true;
    s.treeXPosition = 100;
    s.treeSizePercent = 100;
    s.treeDecorationsEnabled = true;
    s.treeGarlandEnabled = true;

    if (!ReadValue(file, s.snowAmount) ||
        !ReadValue(file, s.effectOpacity) ||
        !ReadValue(file, s.snowEnabled) ||
        !ReadValue(file, s.garlandEnabled) ||
        !ReadValue(file, s.snowGroundEnabled) ||
        !ReadValue(file, s.garlandMode) ||
        !ReadValue(file, s.garlandPalette) ||
        !ReadValue(file, s.garlandCreated) ||
        !ReadValue(file, s.characterEnabled) ||
        !ReadValue(file, s.characterCreated) ||
        !ReadValue(file, s.characterSpeed))
    {
        return false;
    }

    if (version >= 2u)
    {
        if (!ReadValue(file, s.windDirectionDegrees) ||
            !ReadValue(file, s.windSpeed))
        {
            return false;
        }
    }

    if (version >= 3u)
    {
        if (!ReadValue(file, s.treeEnabled) ||
            !ReadValue(file, s.treeXPosition))
        {
            return false;
        }
    }

    if (version >= 4u)
    {
        if (!ReadValue(file, s.treeSizePercent) ||
            !ReadValue(file, s.treeDecorationsEnabled) ||
            !ReadValue(file, s.treeGarlandEnabled))
        {
            return false;
        }
    }

    if (!ReadVector(file, state.garlandPath, 8u * 1024u * 1024u) ||
        !ReadVector(file, state.characterPixels, 64u * 64u * 4u))
    {
        return false;
    }

    s.snowAmount = std::clamp(s.snowAmount, 0, 500);
    s.effectOpacity = std::clamp(s.effectOpacity, 0, 100);
    s.garlandMode = std::clamp(s.garlandMode, 0, 6);
    s.garlandPalette = std::clamp(s.garlandPalette, 0, 5);
    s.characterSpeed = std::clamp(s.characterSpeed, 10, 300);
    s.windDirectionDegrees = std::clamp(s.windDirectionDegrees, -90, 90);
    s.windSpeed = std::clamp(s.windSpeed, 0, 100);
    s.treeXPosition = std::clamp(s.treeXPosition, 0, 100);
    s.treeSizePercent = std::clamp(s.treeSizePercent, 50, 150);

    return true;
}
