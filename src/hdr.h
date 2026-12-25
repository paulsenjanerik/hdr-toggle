#pragma once

#include <windows.h>

#include <string>
#include <vector>

struct Display {
    LUID adapterId{};
    UINT32 targetId = 0;
    std::wstring id;    // Monitor device path; stays the same across reboots.
    std::wstring name;  // Name to show to the user.
    UINT32 width = 0;
    UINT32 height = 0;
    bool hdrSupported = false;
    bool hdrOn = false;
    bool hasHdrStateApi = false;  // Windows 11 24H2 and later.
};

enum class HdrAction { On, Off, Toggle };

// Every display that is currently part of the desktop.
std::vector<Display> EnumerateDisplays();

// Turns HDR on or off for one display. Returns a Win32 error code.
LONG SetHdr(const Display& display, bool on);

// The HDR-capable displays an action applies to: all of them, or those in `selectedIds`.
std::vector<Display> SelectTargets(const std::vector<Display>& displays, bool all,
                                   const std::vector<std::wstring>& selectedIds);

// The state `action` should leave the targets in. Toggle turns HDR on unless it is already on
// everywhere, so displays that are out of step end up in the same state.
bool DesiredState(const std::vector<Display>& targets, HdrAction action);
