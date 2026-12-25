#include "settings.h"

#include <shlobj.h>

#include <algorithm>

namespace {

constexpr wchar_t kSection[] = L"HDR Toggle";
constexpr int kMaxDisplays = 64;

std::wstring ReadString(const std::wstring& path, const std::wstring& key) {
    wchar_t value[1024]{};
    GetPrivateProfileStringW(kSection, key.c_str(), L"", value, ARRAYSIZE(value), path.c_str());
    return value;
}

UINT ReadInt(const std::wstring& path, const wchar_t* key, UINT fallback) {
    return GetPrivateProfileIntW(kSection, key, static_cast<INT>(fallback), path.c_str());
}

std::wstring ParentFolder(const std::wstring& path) {
    return path.substr(0, path.find_last_of(L'\\'));
}

bool FileExists(const std::wstring& path) {
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

}  // namespace

std::wstring ExecutablePath() {
    std::wstring path(MAX_PATH, L'\0');
    for (;;) {
        const DWORD length =
            GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length < path.size()) {
            path.resize(length);
            return path;
        }
        path.resize(path.size() * 2);
    }
}

std::wstring SettingsPath() {
    const std::wstring folder = ParentFolder(ExecutablePath());
    if (FileExists(folder + L"\\portable.txt")) return folder + L"\\settings.ini";

    PWSTR appData = nullptr;
    std::wstring path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appData))) {
        path = std::wstring(appData) + L"\\HDR Toggle\\settings.ini";
    }
    CoTaskMemFree(appData);
    return path;
}

Settings LoadSettings(const std::wstring& path) {
    Settings settings;
    settings.allDisplays = ReadInt(path, L"AllDisplays", 1) != 0;
    settings.leftClickToggles = ReadInt(path, L"LeftClickToggles", 0) != 0;

    const int count = std::min<int>(ReadInt(path, L"DisplayCount", 0), kMaxDisplays);
    for (int i = 1; i <= count; ++i) {
        std::wstring id = ReadString(path, L"Display" + std::to_wstring(i));
        if (!id.empty()) settings.displayIds.push_back(std::move(id));
    }

    const Hotkey hotkey{ReadInt(path, L"HotkeyModifiers", 0) &
                            (MOD_ALT | MOD_CONTROL | MOD_SHIFT | MOD_WIN),
                        ReadInt(path, L"HotkeyKey", 0)};
    if (IsUsableHotkey(hotkey)) settings.hotkey = hotkey;
    return settings;
}

DWORD SaveSettings(const Settings& settings, const std::wstring& path) {
    // The BOM makes the profile API read the file as Unicode.
    std::wstring text = L"\xFEFF[" + std::wstring(kSection) + L"]\r\n";
    const auto add = [&](const std::wstring& key, const std::wstring& value) {
        text += key + L"=" + value + L"\r\n";
    };
    const size_t count = std::min<size_t>(settings.displayIds.size(), kMaxDisplays);
    add(L"AllDisplays", settings.allDisplays ? L"1" : L"0");
    add(L"DisplayCount", std::to_wstring(count));
    for (size_t i = 0; i < count; ++i) {
        add(L"Display" + std::to_wstring(i + 1), settings.displayIds[i]);
    }
    add(L"HotkeyModifiers", std::to_wstring(settings.hotkey.modifiers));
    add(L"HotkeyKey", std::to_wstring(settings.hotkey.key));
    add(L"LeftClickToggles", settings.leftClickToggles ? L"1" : L"0");

    CreateDirectoryW(ParentFolder(path).c_str(), nullptr);

    // Write to a temporary file first so a crash cannot leave a half-written settings file.
    const std::wstring temporary = path + L".tmp";
    const HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    DWORD written = 0;
    const BOOL ok = WriteFile(file, text.data(), static_cast<DWORD>(text.size() * sizeof(wchar_t)),
                              &written, nullptr);
    DWORD error = ok ? ERROR_SUCCESS : GetLastError();
    CloseHandle(file);
    if (error == ERROR_SUCCESS &&
        !MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        error = GetLastError();
    }
    if (error != ERROR_SUCCESS) DeleteFileW(temporary.c_str());
    return error;
}
