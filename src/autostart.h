#pragma once

#include <windows.h>

// Starting with Windows uses the current user's Run key, so it needs no administrator rights and
// also shows up under Startup apps in Task Manager and Windows Settings.

// True if this exe is set to start with Windows and has not been disabled in Task Manager.
bool IsAutostartEnabled();

// Returns a Win32 error code.
LONG SetAutostart(bool enabled);

// If the portable exe has been moved, point the existing entry at its new location.
void RepairAutostart();
