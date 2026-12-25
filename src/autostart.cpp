#include "autostart.h"

#include <string>

#include "settings.h"

namespace {

constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kApprovedKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
constexpr wchar_t kValueName[] = L"HDR Toggle";

// The path of the exe in the Run entry, or an empty string if there is none.
std::wstring RegisteredPath() {
    wchar_t command[1024]{};
    DWORD size = sizeof(command);
    if (RegGetValueW(HKEY_CURRENT_USER, kRunKey, kValueName, RRF_RT_REG_SZ, nullptr, command,
                     &size) != ERROR_SUCCESS) {
        return {};
    }
    const std::wstring text = command;
    const size_t end = text.find(L'"', 1);
    if (text.empty() || text[0] != L'"' || end == std::wstring::npos) return {};
    return text.substr(1, end - 1);
}

bool IsRegisteredToThisExe() {
    return _wcsicmp(RegisteredPath().c_str(), ExecutablePath().c_str()) == 0;
}

LONG WriteRunEntry() {
    const std::wstring command = L"\"" + ExecutablePath() + L"\" --background";
    return RegSetKeyValueW(HKEY_CURRENT_USER, kRunKey, kValueName, REG_SZ, command.c_str(),
                           static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t)));
}

}  // namespace

bool IsAutostartEnabled() {
    if (!IsRegisteredToThisExe()) return false;

    // Task Manager keeps its own flag. The first byte is odd when the entry is disabled.
    BYTE approved[64]{};
    DWORD size = sizeof(approved);
    const LONG result = RegGetValueW(HKEY_CURRENT_USER, kApprovedKey, kValueName,
                                     RRF_RT_REG_BINARY, nullptr, approved, &size);
    return result != ERROR_SUCCESS || (approved[0] & 1) == 0;
}

LONG SetAutostart(bool enabled) {
    if (enabled) {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, kApprovedKey, kValueName);
        return WriteRunEntry();
    }
    // Leave the entry alone if it belongs to another copy of the app.
    if (!IsRegisteredToThisExe()) return ERROR_SUCCESS;
    RegDeleteKeyValueW(HKEY_CURRENT_USER, kApprovedKey, kValueName);
    return RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, kValueName);
}

void RepairAutostart() {
    const std::wstring registered = RegisteredPath();
    if (!registered.empty() &&
        GetFileAttributesW(registered.c_str()) == INVALID_FILE_ATTRIBUTES) {
        WriteRunEntry();
    }
}
