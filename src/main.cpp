// HDR Toggle: a notification area icon that switches HDR on and off.

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <windowsx.h>

#include <string>
#include <vector>

#include "autostart.h"
#include "hdr.h"
#include "resource.h"
#include "settings.h"
#include "settings_dialog.h"

namespace {

constexpr wchar_t kAppName[] = L"HDR Toggle";
constexpr wchar_t kWindowClass[] = L"HDRToggle.MainWindow";
constexpr wchar_t kMutexName[] = L"Local\\HDRToggle.SingleInstance";

constexpr UINT WM_APP_TRAY = WM_APP + 1;
constexpr UINT WM_APP_SHOW_SETTINGS = WM_APP + 2;

constexpr UINT kTrayId = 1;
constexpr int kHotkeyId = 1;
constexpr UINT_PTR kTrayRetryTimer = 1;

enum MenuCommand : UINT { kMenuOn = 1, kMenuOff, kMenuSettings, kMenuExit };

std::wstring JoinNames(const std::vector<Display>& displays) {
    std::wstring names;
    for (const auto& display : displays) {
        if (!names.empty()) names += L", ";
        names += display.name;
    }
    return names;
}

// Returns an empty string on success, otherwise a message for the user.
std::wstring PerformAction(HdrAction action, const Settings& settings) {
    const auto targets =
        SelectTargets(EnumerateDisplays(), settings.allDisplays, settings.displayIds);
    if (targets.empty()) {
        return settings.allDisplays
                   ? L"None of the connected displays support HDR."
                   : L"None of the displays chosen in the settings are connected and support HDR.";
    }

    const bool on = DesiredState(targets, action);
    std::vector<Display> failed;
    for (const auto& display : targets) {
        if (display.hdrOn != on && SetHdr(display, on) != ERROR_SUCCESS) failed.push_back(display);
    }
    if (failed.empty()) return {};
    return std::wstring(L"Windows could not turn HDR ") + (on ? L"on" : L"off") + L" for " +
           JoinNames(failed) + L".";
}

class App final : public SettingsHost {
public:
    explicit App(HINSTANCE instance)
        : instance_(instance), settingsPath_(SettingsPath()), settings_(LoadSettings(settingsPath_)) {}

    int Run(bool background) {
        const bool firstRun = GetFileAttributesW(settingsPath_.c_str()) == INVALID_FILE_ATTRIBUTES;
        taskbarCreated_ = RegisterWindowMessageW(L"TaskbarCreated");

        WNDCLASSEXW windowClass{sizeof(windowClass)};
        windowClass.lpfnWndProc = WindowProc;
        windowClass.hInstance = instance_;
        windowClass.lpszClassName = kWindowClass;
        RegisterClassExW(&windowClass);
        // A hidden top-level window rather than a message-only one: only top-level windows receive
        // broadcasts such as WM_DISPLAYCHANGE and TaskbarCreated.
        if (!CreateWindowExW(WS_EX_TOOLWINDOW, kWindowClass, kAppName, WS_POPUP, 0, 0, 0, 0,
                             nullptr, nullptr, instance_, this)) {
            return 1;
        }

        RepairAutostart();
        AddTrayIcon();
        if (!RegisterCurrentHotkey()) {
            Notify(L"The keyboard shortcut " + FormatHotkey(settings_.hotkey) +
                   L" is used by another program. You can choose a different one in the settings.");
        }
        if (firstRun && !background) ShowSettings();

        MSG message;
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            if (settingsDialog_ && IsDialogMessageW(settingsDialog_, &message)) continue;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        return 0;
    }

    const Settings& CurrentSettings() const override { return settings_; }

    bool ApplySettings(const Settings& settings, std::wstring& error) override {
        const Settings previous = settings_;
        settings_ = settings;
        if (!RegisterCurrentHotkey()) {
            error = L"The keyboard shortcut " + FormatHotkey(settings.hotkey) +
                    L" is already used by Windows or another program. Choose a different one.";
        } else if (SaveSettings(settings, settingsPath_) != ERROR_SUCCESS) {
            error = L"The settings could not be saved to:\n" + settingsPath_;
        } else {
            UpdateTrayIcon();
            return true;
        }
        settings_ = previous;
        RegisterCurrentHotkey();
        return false;
    }

    void SuspendHotkey(bool suspend) override {
        if (suspend) {
            UnregisterHotKey(window_, kHotkeyId);
        } else {
            RegisterCurrentHotkey();
        }
    }

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == WM_NCCREATE) {
            auto* app =
                static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
            app->window_ = window;
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        }
        auto* app = reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        return app ? app->HandleMessage(message, wParam, lParam)
                   : DefWindowProcW(window, message, wParam, lParam);
    }

    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == taskbarCreated_ && message != 0) {
            // Explorer restarted, so the icon is gone.
            AddTrayIcon();
            return 0;
        }
        switch (message) {
            case WM_APP_TRAY:
                OnTrayEvent(LOWORD(lParam), POINT{GET_X_LPARAM(wParam), GET_Y_LPARAM(wParam)});
                return 0;
            case WM_APP_SHOW_SETTINGS:
                ShowSettings();
                return 0;
            case WM_HOTKEY:
                Switch(HdrAction::Toggle);
                return 0;
            case WM_DISPLAYCHANGE:
                UpdateTrayIcon();
                if (settingsDialog_) RefreshSettingsDialog(settingsDialog_);
                return 0;
            case WM_SETTINGCHANGE:
                if (lParam && wcscmp(reinterpret_cast<const wchar_t*>(lParam),
                                     L"ImmersiveColorSet") == 0) {
                    UpdateTrayIcon();
                }
                return 0;
            case WM_DPICHANGED:
                UpdateTrayIcon();
                return 0;
            case WM_TIMER:
                if (wParam == kTrayRetryTimer) AddTrayIcon();
                return 0;
            case WM_ENDSESSION:
                if (wParam) DestroyWindow(window_);
                return 0;
            case WM_DESTROY: {
                if (settingsDialog_) DestroyWindow(settingsDialog_);
                UnregisterHotKey(window_, kHotkeyId);
                NOTIFYICONDATAW data = TrayData();
                Shell_NotifyIconW(NIM_DELETE, &data);
                PostQuitMessage(0);
                return 0;
            }
        }
        return DefWindowProcW(window_, message, wParam, lParam);
    }

    std::vector<Display> Targets() const {
        return SelectTargets(EnumerateDisplays(), settings_.allDisplays, settings_.displayIds);
    }

    void Switch(HdrAction action) {
        const std::wstring error = PerformAction(action, settings_);
        if (!error.empty()) Notify(error);

        // Switching takes a moment. Forget shortcut presses made meanwhile, or an impatient second
        // press would undo the first one.
        MSG ignored;
        while (PeekMessageW(&ignored, window_, WM_HOTKEY, WM_HOTKEY, PM_REMOVE)) {
        }
        UpdateTrayIcon();
        if (settingsDialog_) RefreshSettingsDialog(settingsDialog_);
    }

    bool RegisterCurrentHotkey() {
        UnregisterHotKey(window_, kHotkeyId);
        if (settings_.hotkey.key == 0) return true;
        return RegisterHotKey(window_, kHotkeyId, settings_.hotkey.modifiers | MOD_NOREPEAT,
                              settings_.hotkey.key);
    }

    // --- Tray icon ---

    NOTIFYICONDATAW TrayData() const {
        NOTIFYICONDATAW data{sizeof(data)};
        data.hWnd = window_;
        data.uID = kTrayId;
        return data;
    }

    void FillTrayAppearance(NOTIFYICONDATAW& data) {
        // White text disappears on a light taskbar, so use the icon with a black background there.
        DWORD lightTaskbar = 0;
        DWORD size = sizeof(lightTaskbar);
        RegGetValueW(HKEY_CURRENT_USER,
                     L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &lightTaskbar, &size);

        HICON icon = nullptr;
        LoadIconMetric(instance_, MAKEINTRESOURCEW(lightTaskbar ? IDI_APP : IDI_TRAY), LIM_SMALL,
                       &icon);
        if (icon) {
            if (trayIcon_) DestroyIcon(trayIcon_);
            trayIcon_ = icon;
        }

        std::wstring tip;
        for (const auto& display : Targets()) {
            if (!tip.empty()) tip += L"\n";
            tip += display.name + (display.hdrOn ? L": HDR on" : L": HDR off");
        }
        if (tip.empty()) tip = L"HDR Toggle: no HDR display";

        data.uFlags |= NIF_ICON | NIF_TIP | NIF_SHOWTIP;
        data.hIcon = trayIcon_;
        wcsncpy_s(data.szTip, tip.c_str(), _TRUNCATE);
    }

    void AddTrayIcon() {
        KillTimer(window_, kTrayRetryTimer);
        NOTIFYICONDATAW data = TrayData();
        FillTrayAppearance(data);
        data.uFlags |= NIF_MESSAGE;
        data.uCallbackMessage = WM_APP_TRAY;
        // During sign-in the taskbar may not be ready to accept icons yet.
        if (!Shell_NotifyIconW(NIM_ADD, &data) && !Shell_NotifyIconW(NIM_MODIFY, &data)) {
            SetTimer(window_, kTrayRetryTimer, 2000, nullptr);
            return;
        }
        data.uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIconW(NIM_SETVERSION, &data);
    }

    void UpdateTrayIcon() {
        NOTIFYICONDATAW data = TrayData();
        FillTrayAppearance(data);
        Shell_NotifyIconW(NIM_MODIFY, &data);
    }

    void Notify(const std::wstring& text) {
        NOTIFYICONDATAW data = TrayData();
        data.uFlags = NIF_INFO;
        data.dwInfoFlags = NIIF_WARNING;
        wcsncpy_s(data.szInfoTitle, kAppName, _TRUNCATE);
        wcsncpy_s(data.szInfo, text.c_str(), _TRUNCATE);
        Shell_NotifyIconW(NIM_MODIFY, &data);
    }

    void OnTrayEvent(UINT event, POINT position) {
        switch (event) {
            case WM_CONTEXTMENU:
                ShowMenu(position);
                break;
            case NIN_SELECT:
            case NIN_KEYSELECT: {
                if (!settings_.leftClickToggles) {
                    ShowMenu(position);
                    break;
                }
                // A double-click arrives as two clicks and would switch back again.
                const ULONGLONG now = GetTickCount64();
                if (now - lastClick_ > GetDoubleClickTime()) Switch(HdrAction::Toggle);
                lastClick_ = GetTickCount64();
                break;
            }
        }
    }

    void ShowMenu(POINT position) {
        const auto targets = Targets();
        bool allOn = !targets.empty();
        bool allOff = !targets.empty();
        for (const auto& display : targets) (display.hdrOn ? allOff : allOn) = false;

        const UINT available = targets.empty() ? MF_GRAYED : MF_ENABLED;
        const HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING | available, kMenuOn, L"HDR o&n");
        AppendMenuW(menu, MF_STRING | available, kMenuOff, L"HDR o&ff");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, kMenuSettings, L"&Settings...");
        AppendMenuW(menu, MF_STRING, kMenuExit, L"E&xit");
        if (allOn) CheckMenuRadioItem(menu, kMenuOn, kMenuOff, kMenuOn, MF_BYCOMMAND);
        if (allOff) CheckMenuRadioItem(menu, kMenuOn, kMenuOff, kMenuOff, MF_BYCOMMAND);

        // Without this the menu stays open when the user clicks somewhere else.
        SetForegroundWindow(window_);
        const UINT alignment =
            GetSystemMetrics(SM_MENUDROPALIGNMENT) ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
        const int command =
            TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON | alignment,
                             position.x, position.y, window_, nullptr);
        PostMessageW(window_, WM_NULL, 0, 0);
        DestroyMenu(menu);

        switch (command) {
            case kMenuOn: Switch(HdrAction::On); break;
            case kMenuOff: Switch(HdrAction::Off); break;
            case kMenuSettings: ShowSettings(); break;
            case kMenuExit: DestroyWindow(window_); break;
        }
    }

    void ShowSettings() {
        if (!settingsDialog_ || !IsWindow(settingsDialog_)) {
            settingsDialog_ = CreateSettingsDialog(instance_, *this);
        }
        ShowWindow(settingsDialog_, SW_SHOWNORMAL);
        SetForegroundWindow(settingsDialog_);
    }

    HINSTANCE instance_;
    HWND window_ = nullptr;
    HWND settingsDialog_ = nullptr;
    HICON trayIcon_ = nullptr;
    UINT taskbarCreated_ = 0;
    ULONGLONG lastClick_ = 0;
    std::wstring settingsPath_;
    Settings settings_;
};

// Asks a running instance to exit and waits until its exe file is no longer in use.
void CloseRunningInstance() {
    const HWND window = FindWindowW(kWindowClass, nullptr);
    if (!window) return;
    DWORD processId = 0;
    GetWindowThreadProcessId(window, &processId);
    const HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, processId);
    PostMessageW(window, WM_CLOSE, 0, 0);
    if (process) {
        WaitForSingleObject(process, 5000);
        CloseHandle(process);
    }
}

int RunCommand(HdrAction action) {
    return PerformAction(action, LoadSettings(SettingsPath())).empty() ? 0 : 1;
}

void ShowUsage() {
    MessageBoxW(nullptr,
                L"HDRToggle.exe [option]\n\n"
                L"--on\tTurn HDR on and exit\n"
                L"--off\tTurn HDR off and exit\n"
                L"--toggle\tSwitch HDR to the opposite state and exit\n"
                L"--exit\tClose the running tray icon\n"
                L"--background\tStart without opening any window\n\n"
                L"Without an option the tray icon starts. If it is already running, its settings "
                L"open.",
                kAppName, MB_OK | MB_ICONINFORMATION);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    const std::wstring option = __argc > 1 ? __wargv[1] : L"";
    if (option == L"--on") return RunCommand(HdrAction::On);
    if (option == L"--off") return RunCommand(HdrAction::Off);
    if (option == L"--toggle") return RunCommand(HdrAction::Toggle);
    if (option == L"--exit") {
        CloseRunningInstance();
        return 0;
    }
    if (option == L"--uninstall") {  // Used by the installer.
        CloseRunningInstance();
        SetAutostart(false);
        return 0;
    }
    const bool background = option == L"--background";
    if (!option.empty() && !background) {
        ShowUsage();
        return 2;
    }

    CreateMutexW(nullptr, FALSE, kMutexName);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        const HWND window = FindWindowW(kWindowClass, nullptr);
        if (window && !background) {
            DWORD processId = 0;
            GetWindowThreadProcessId(window, &processId);
            AllowSetForegroundWindow(processId);
            PostMessageW(window, WM_APP_SHOW_SETTINGS, 0, 0);
        }
        return 0;
    }

    const INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    return App(instance).Run(background);
}
