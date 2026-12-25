#pragma once

#include <windows.h>

#include <string>

#include "settings.h"

// What the settings window needs from the app.
class SettingsHost {
public:
    virtual const Settings& CurrentSettings() const = 0;
    // Puts the new settings into effect and saves them. On failure nothing changes and `error`
    // says why.
    virtual bool ApplySettings(const Settings& settings, std::wstring& error) = 0;
    // The current shortcut must not fire while the user is pressing a new one.
    virtual void SuspendHotkey(bool suspend) = 0;

protected:
    ~SettingsHost() = default;
};

// Opens the modeless settings window. `host` must outlive it.
HWND CreateSettingsDialog(HINSTANCE instance, SettingsHost& host);

// Reads the display list again, for example after a monitor was connected.
void RefreshSettingsDialog(HWND dialog);
