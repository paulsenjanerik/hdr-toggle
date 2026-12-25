#pragma once

#include <string>
#include <vector>

#include "hotkey.h"

struct Settings {
    bool allDisplays = true;
    std::vector<std::wstring> displayIds;  // Used when allDisplays is false.
    Hotkey hotkey;
    bool leftClickToggles = false;

    bool operator==(const Settings&) const = default;
};

// settings.ini next to the exe if portable.txt is there, otherwise in %APPDATA%\HDR Toggle.
std::wstring SettingsPath();

// Missing or invalid values fall back to their defaults.
Settings LoadSettings(const std::wstring& path);

// Returns a Win32 error code.
DWORD SaveSettings(const Settings& settings, const std::wstring& path);

std::wstring ExecutablePath();
