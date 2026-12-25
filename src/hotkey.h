#pragma once

#include <windows.h>

#include <string>

struct Hotkey {
    UINT modifiers = 0;  // MOD_CONTROL, MOD_ALT, MOD_SHIFT, MOD_WIN
    UINT key = 0;        // Virtual-key code; 0 means no shortcut.

    bool operator==(const Hotkey&) const = default;
};

bool IsModifierKey(UINT key);

// A global shortcut takes the key away from every other program, so keys used for typing need
// Ctrl, Alt or Win. Function and media keys may be used alone.
bool IsUsableHotkey(const Hotkey& hotkey);

// For example "Ctrl + Alt + H". Empty if there is no shortcut.
std::wstring FormatHotkey(const Hotkey& hotkey);
