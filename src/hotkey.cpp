#include "hotkey.h"

namespace {

std::wstring KeyName(UINT key) {
    if (key >= VK_F1 && key <= VK_F24) return L"F" + std::to_wstring(key - VK_F1 + 1);
    if (key == VK_PAUSE) return L"Pause";  // Shares its scan code with Num Lock.

    UINT scanCode = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
    switch (key) {
        // Without the extended bit these are named after their numeric keypad twins.
        case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END: case VK_PRIOR: case VK_NEXT:
        case VK_LEFT: case VK_RIGHT: case VK_UP: case VK_DOWN: case VK_DIVIDE: case VK_NUMLOCK:
        case VK_SNAPSHOT: case VK_APPS:
            scanCode |= KF_EXTENDED;
            break;
    }
    wchar_t name[64]{};
    if (scanCode != 0 && GetKeyNameTextW(static_cast<LONG>(scanCode << 16), name, ARRAYSIZE(name))) {
        return name;
    }
    wchar_t code[16];
    swprintf_s(code, L"Key 0x%02X", key);
    return code;
}

}  // namespace

bool IsModifierKey(UINT key) {
    switch (key) {
        case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
        case VK_MENU: case VK_LMENU: case VK_RMENU:
        case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
        case VK_LWIN: case VK_RWIN:
            return true;
    }
    return false;
}

bool IsUsableHotkey(const Hotkey& hotkey) {
    if (hotkey.key == 0 || hotkey.key > 0xFE || IsModifierKey(hotkey.key)) return false;
    if (hotkey.modifiers & (MOD_CONTROL | MOD_ALT | MOD_WIN)) return true;
    return (hotkey.key >= VK_F1 && hotkey.key <= VK_F24) || hotkey.key == VK_PAUSE ||
           hotkey.key == VK_SCROLL ||
           (hotkey.key >= VK_BROWSER_BACK && hotkey.key <= VK_LAUNCH_APP2);
}

std::wstring FormatHotkey(const Hotkey& hotkey) {
    if (hotkey.key == 0) return {};
    std::wstring text;
    if (hotkey.modifiers & MOD_WIN) text += L"Win + ";
    if (hotkey.modifiers & MOD_CONTROL) text += L"Ctrl + ";
    if (hotkey.modifiers & MOD_ALT) text += L"Alt + ";
    if (hotkey.modifiers & MOD_SHIFT) text += L"Shift + ";
    return text + KeyName(hotkey.key);
}
