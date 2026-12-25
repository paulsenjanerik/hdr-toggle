// Tests for the logic that does not depend on which monitors are connected.

#include <windows.h>

#include <cstdio>
#include <string>
#include <vector>

#include "hdr.h"
#include "hotkey.h"
#include "settings.h"

namespace {

int failures = 0;

#define CHECK(condition)                                                  \
    do {                                                                  \
        if (!(condition)) {                                               \
            std::printf("%s(%d): %s\n", __FILE__, __LINE__, #condition);  \
            ++failures;                                                   \
        }                                                                 \
    } while (false)

Display MakeDisplay(const wchar_t* id, bool supported, bool on) {
    Display display;
    display.id = id;
    display.hdrSupported = supported;
    display.hdrOn = on;
    return display;
}

void TestTargets() {
    const std::vector<Display> displays{MakeDisplay(L"a", true, false),
                                        MakeDisplay(L"b", true, true),
                                        MakeDisplay(L"c", false, false)};

    CHECK(SelectTargets(displays, true, {}).size() == 2);
    const auto selected = SelectTargets(displays, false, {L"b", L"c", L"not connected"});
    CHECK(selected.size() == 1 && selected[0].id == L"b");
    CHECK(SelectTargets(displays, false, {}).empty());
}

void TestDesiredState() {
    const auto on = MakeDisplay(L"a", true, true);
    const auto off = MakeDisplay(L"b", true, false);

    CHECK(DesiredState({on, off}, HdrAction::On));
    CHECK(!DesiredState({on, off}, HdrAction::Off));
    CHECK(DesiredState({off, off}, HdrAction::Toggle));
    CHECK(DesiredState({on, off}, HdrAction::Toggle));
    CHECK(!DesiredState({on, on}, HdrAction::Toggle));
}

void TestHotkeys() {
    CHECK(IsUsableHotkey({MOD_CONTROL | MOD_ALT, 'H'}));
    CHECK(IsUsableHotkey({MOD_WIN, 'H'}));
    CHECK(IsUsableHotkey({0, VK_F9}));
    CHECK(IsUsableHotkey({MOD_SHIFT, VK_F13}));
    CHECK(!IsUsableHotkey({0, 'H'}));
    CHECK(!IsUsableHotkey({MOD_SHIFT, 'H'}));
    CHECK(!IsUsableHotkey({MOD_CONTROL, VK_MENU}));
    CHECK(!IsUsableHotkey({}));

    CHECK(FormatHotkey({}).empty());
    CHECK(FormatHotkey({MOD_CONTROL | MOD_ALT, 'H'}) == L"Ctrl + Alt + H");
    CHECK(FormatHotkey({MOD_WIN | MOD_SHIFT, VK_F13}) == L"Win + Shift + F13");
}

void TestSettings() {
    wchar_t folder[MAX_PATH];
    GetTempPathW(ARRAYSIZE(folder), folder);
    const std::wstring path =
        std::wstring(folder) + L"hdrtoggle-test-" + std::to_wstring(GetCurrentProcessId()) + L".ini";

    CHECK(LoadSettings(path) == Settings{});  // The file does not exist.

    Settings settings;
    settings.allDisplays = false;
    settings.displayIds = {L"\\\\?\\DISPLAY#ABC1234#5&1a2b&0&UID1#{e6f07b5f}", L"sk\u00E6rm \u5C4F"};
    settings.hotkey = {MOD_CONTROL | MOD_ALT, 'H'};
    settings.leftClickToggles = true;
    CHECK(SaveSettings(settings, path) == ERROR_SUCCESS);
    CHECK(LoadSettings(path) == settings);

    // A shorter list must not leave old entries behind.
    settings.displayIds.pop_back();
    CHECK(SaveSettings(settings, path) == ERROR_SUCCESS);
    CHECK(LoadSettings(path) == settings);

    // A hand-edited shortcut that would block normal typing is ignored.
    settings.hotkey = {0, 'H'};
    CHECK(SaveSettings(settings, path) == ERROR_SUCCESS);
    CHECK(LoadSettings(path).hotkey == Hotkey{});

    DeleteFileW(path.c_str());
    CHECK(SaveSettings(settings, L"Z:\\missing\\folder\\settings.ini") != ERROR_SUCCESS);
}

}  // namespace

int main() {
    TestTargets();
    TestDesiredState();
    TestHotkeys();
    TestSettings();
    if (failures == 0) std::puts("All tests passed.");
    return failures;
}
