#include "Persistence.h"

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#pragma comment(lib, "shell32.lib")
#endif

#include <filesystem>
#include <fstream>
#include <cstring>

namespace
{
    constexpr std::uint32_t MAGIC = 0x31434453u; // SDC1
    constexpr std::uint32_t VERSION = 1u;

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

std::wstring Persistence::GetPath()
{
#ifdef _WIN32
    wchar_t appData[MAX_PATH]{};

    if (SHGetFolderPathW(
            nullptr,
            CSIDL_APPDATA,
            nullptr,
            SHGFP_TYPE_CURRENT,
            appData) == S_OK)
    {
        std::filesystem::path directory(appData);
        directory /= L"ChristmasDesktop";
        std::error_code error;
        std::filesystem::create_directories(directory, error);
        return (directory / L"state.dat").wstring();
    }
#endif

    return L"state.dat";
}

bool Persistence::Save(const PersistedState& state)
{
    const std::wstring path = GetPath();
    const std::filesystem::path filePath(path);
    const std::filesystem::path tempPath = filePath.string() + ".tmp";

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
        !WriteValue(file, s.characterSpeed))
    {
        return false;
    }

    if (!WriteVector(file, state.garlandPath) ||
        !WriteVector(file, state.characterPixels))
    {
        return false;
    }

    file.flush();
    file.close();

    std::error_code error;
    std::filesystem::rename(tempPath, filePath, error);

    if (error)
    {
        std::filesystem::remove(filePath, error);
        error.clear();
        std::filesystem::rename(tempPath, filePath, error);
    }

    return !error;
}

bool Persistence::Load(PersistedState& state)
{
    const std::wstring path = GetPath();

    std::ifstream file(
        std::filesystem::path(path),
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

    if (magic != MAGIC || version != VERSION)
        return false;

    auto& s = state.settings;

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

    if (!ReadVector(file, state.garlandPath, 8u * 1024u * 1024u) ||
        !ReadVector(file, state.characterPixels, 64u * 64u * 4u))
    {
        return false;
    }

    s.snowAmount = (s.snowAmount < 0) ? 0 : (s.snowAmount > 500 ? 500 : s.snowAmount);
    s.effectOpacity = (s.effectOpacity < 0) ? 0 : (s.effectOpacity > 100 ? 100 : s.effectOpacity);
    s.garlandMode = (s.garlandMode < 0) ? 0 : (s.garlandMode > 6 ? 6 : s.garlandMode);
    s.garlandPalette = (s.garlandPalette < 0) ? 0 : (s.garlandPalette > 5 ? 5 : s.garlandPalette);
    s.characterSpeed = (s.characterSpeed < 10) ? 10 : (s.characterSpeed > 300 ? 300 : s.characterSpeed);

    return true;
}
