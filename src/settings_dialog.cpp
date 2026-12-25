#include "settings_dialog.h"

#include <commctrl.h>

#include <algorithm>
#include <memory>
#include <vector>

#include "autostart.h"
#include "hdr.h"
#include "resource.h"

namespace {

constexpr UINT WM_APP_REFRESH = WM_APP + 1;
constexpr UINT WM_APP_LAYOUT = WM_APP + 2;

struct DialogState {
    SettingsHost& host;
    std::vector<Display> displays;
    std::vector<std::wstring> checkedIds;  // Includes displays that are not connected right now.
    Hotkey hotkey;
    bool filling = false;
};

DialogState& State(HWND dialog) {
    return *reinterpret_cast<DialogState*>(GetWindowLongPtrW(dialog, DWLP_USER));
}

void ShowHotkey(HWND dialog) {
    SetDlgItemTextW(dialog, IDC_HOTKEY, FormatHotkey(State(dialog).hotkey).c_str());
    EnableWindow(GetDlgItem(dialog, IDC_HOTKEY_CLEAR), State(dialog).hotkey.key != 0);
}

void LayoutColumns(HWND dialog) {
    const HWND list = GetDlgItem(dialog, IDC_DISPLAY_LIST);
    RECT client;
    GetClientRect(list, &client);
    const int width = client.right;
    const int resolution = MulDiv(width, 27, 100);
    const int hdr = MulDiv(width, 24, 100);
    ListView_SetColumnWidth(list, 0, width - resolution - hdr);
    ListView_SetColumnWidth(list, 1, resolution);
    ListView_SetColumnWidth(list, 2, hdr);
}

void FillDisplays(HWND dialog) {
    auto& state = State(dialog);
    const HWND list = GetDlgItem(dialog, IDC_DISPLAY_LIST);
    state.displays = EnumerateDisplays();

    state.filling = true;
    ListView_DeleteAllItems(list);
    for (int i = 0; i < static_cast<int>(state.displays.size()); ++i) {
        auto& display = state.displays[i];
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.pszText = display.name.data();
        ListView_InsertItem(list, &item);

        std::wstring resolution =
            std::to_wstring(display.width) + L" \u00D7 " + std::to_wstring(display.height);
        ListView_SetItemText(list, i, 1, resolution.data());
        wchar_t on[] = L"On";
        wchar_t off[] = L"Off";
        wchar_t unsupported[] = L"Not supported";
        ListView_SetItemText(list, i, 2,
                             !display.hdrSupported ? unsupported : display.hdrOn ? on : off);

        const bool checked = std::find(state.checkedIds.begin(), state.checkedIds.end(),
                                       display.id) != state.checkedIds.end();
        ListView_SetCheckState(list, i, checked);
    }
    state.filling = false;
}

void UpdateListEnabled(HWND dialog) {
    const HWND list = GetDlgItem(dialog, IDC_DISPLAY_LIST);
    const bool enabled = IsDlgButtonChecked(dialog, IDC_SELECTED_DISPLAYS) == BST_CHECKED;
    EnableWindow(list, enabled);
    // A disabled list view does not gray out its text by itself.
    ListView_SetTextColor(list, GetSysColor(enabled ? COLOR_WINDOWTEXT : COLOR_GRAYTEXT));
}

void OnItemChecked(HWND dialog, const NMLISTVIEW& change) {
    auto& state = State(dialog);
    const UINT stateChange = (change.uOldState ^ change.uNewState) & LVIS_STATEIMAGEMASK;
    if (state.filling || !(change.uChanged & LVIF_STATE) || stateChange == 0) return;
    if (change.iItem < 0 || change.iItem >= static_cast<int>(state.displays.size())) return;

    const std::wstring& id = state.displays[change.iItem].id;
    std::erase(state.checkedIds, id);
    if (ListView_GetCheckState(change.hdr.hwndFrom, change.iItem)) state.checkedIds.push_back(id);
}

UINT PressedModifiers() {
    const auto down = [](int key) { return GetKeyState(key) < 0; };
    UINT modifiers = 0;
    if (down(VK_CONTROL)) modifiers |= MOD_CONTROL;
    if (down(VK_MENU)) modifiers |= MOD_ALT;
    if (down(VK_SHIFT)) modifiers |= MOD_SHIFT;
    if (down(VK_LWIN) || down(VK_RWIN)) modifiers |= MOD_WIN;
    return modifiers;
}

// Turns the edit box into a field that records the key combination pressed in it.
LRESULT CALLBACK HotkeyBoxProc(HWND box, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR,
                               DWORD_PTR) {
    const HWND dialog = GetParent(box);
    switch (message) {
        case WM_GETDLGCODE: {
            // Plain Tab, Enter and Esc keep their usual meaning in the dialog.
            const auto* key = reinterpret_cast<const MSG*>(lParam);
            const bool navigation = key && (key->wParam == VK_TAB || key->wParam == VK_RETURN ||
                                            key->wParam == VK_ESCAPE);
            if (navigation && !(PressedModifiers() & (MOD_CONTROL | MOD_ALT | MOD_WIN))) break;
            return DLGC_WANTALLKEYS;
        }
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            const UINT key = static_cast<UINT>(wParam);
            const UINT modifiers = PressedModifiers();
            if (key == VK_F4 && modifiers == MOD_ALT) break;
            if (key == VK_TAB && !(modifiers & ~MOD_SHIFT)) break;
            if (IsModifierKey(key)) return 0;

            auto& state = State(dialog);
            const Hotkey hotkey{modifiers, key};
            if (IsUsableHotkey(hotkey)) {
                state.hotkey = hotkey;
            } else if (key == VK_BACK || key == VK_DELETE) {
                state.hotkey = {};
            } else {
                EDITBALLOONTIP tip{sizeof(tip)};
                tip.pszTitle = L"Add Ctrl, Alt or Win";
                tip.pszText = L"This key is used for typing, so it needs to be combined with "
                              L"Ctrl, Alt or Win.";
                Edit_ShowBalloonTip(box, &tip);
                return 0;
            }
            Edit_HideBalloonTip(box);
            ShowHotkey(dialog);
            return 0;
        }
        case WM_KEYUP:
        case WM_SYSKEYUP:
        case WM_CHAR:
        case WM_SYSCHAR:
        case WM_DEADCHAR:
        case WM_SYSDEADCHAR:
        case WM_PASTE:
        case WM_CUT:
        case WM_CLEAR:
        case WM_UNDO:
        case WM_CONTEXTMENU:
            return 0;
        case WM_NCDESTROY:
            RemoveWindowSubclass(box, HotkeyBoxProc, 0);
            break;
    }
    return DefSubclassProc(box, message, wParam, lParam);
}

void InitDialog(HWND dialog, HINSTANCE instance) {
    auto& state = State(dialog);
    const Settings& settings = state.host.CurrentSettings();
    state.checkedIds = settings.displayIds;
    state.hotkey = settings.hotkey;

    SendMessageW(dialog, WM_SETICON, ICON_SMALL,
                 reinterpret_cast<LPARAM>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                                     GetSystemMetrics(SM_CXSMICON),
                                                     GetSystemMetrics(SM_CYSMICON), LR_SHARED)));
    SendMessageW(dialog, WM_SETICON, ICON_BIG,
                 reinterpret_cast<LPARAM>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                                     GetSystemMetrics(SM_CXICON),
                                                     GetSystemMetrics(SM_CYICON), LR_SHARED)));

    const HWND list = GetDlgItem(dialog, IDC_DISPLAY_LIST);
    ListView_SetExtendedListViewStyle(
        list, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    const wchar_t* titles[] = {L"Display", L"Resolution", L"HDR"};
    for (int i = 0; i < 3; ++i) {
        LVCOLUMNW column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.cx = 50;
        column.pszText = const_cast<wchar_t*>(titles[i]);
        ListView_InsertColumn(list, i, &column);
    }
    LayoutColumns(dialog);
    FillDisplays(dialog);

    CheckRadioButton(dialog, IDC_ALL_DISPLAYS, IDC_SELECTED_DISPLAYS,
                     settings.allDisplays ? IDC_ALL_DISPLAYS : IDC_SELECTED_DISPLAYS);
    UpdateListEnabled(dialog);

    const HWND box = GetDlgItem(dialog, IDC_HOTKEY);
    SetWindowSubclass(box, HotkeyBoxProc, 0, 0);
    Edit_SetCueBannerTextFocused(box, L"Press a key combination", TRUE);
    ShowHotkey(dialog);

    CheckDlgButton(dialog, IDC_AUTOSTART, IsAutostartEnabled() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dialog, IDC_LEFT_CLICK, settings.leftClickToggles ? BST_CHECKED : BST_UNCHECKED);
}

void ShowError(HWND dialog, const std::wstring& text) {
    MessageBoxW(dialog, text.c_str(), L"HDR Toggle", MB_OK | MB_ICONWARNING);
}

// Returns false if something needs the user's attention before the window can close.
bool Save(HWND dialog) {
    auto& state = State(dialog);
    Settings settings;
    settings.allDisplays = IsDlgButtonChecked(dialog, IDC_ALL_DISPLAYS) == BST_CHECKED;
    settings.displayIds = state.checkedIds;
    settings.hotkey = state.hotkey;
    settings.leftClickToggles = IsDlgButtonChecked(dialog, IDC_LEFT_CLICK) == BST_CHECKED;

    if (!settings.allDisplays && settings.displayIds.empty()) {
        ShowError(dialog, L"Choose at least one display.");
        return false;
    }

    std::wstring error;
    if (!state.host.ApplySettings(settings, error)) {
        ShowError(dialog, error);
        return false;
    }

    const bool autostart = IsDlgButtonChecked(dialog, IDC_AUTOSTART) == BST_CHECKED;
    if (autostart != IsAutostartEnabled() && SetAutostart(autostart) != ERROR_SUCCESS) {
        ShowError(dialog, L"The \"Start with Windows\" setting could not be changed.");
        return false;
    }
    return true;
}

INT_PTR CALLBACK DialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_INITDIALOG:
            SetWindowLongPtrW(dialog, DWLP_USER, lParam);
            InitDialog(dialog, reinterpret_cast<HINSTANCE>(
                                   GetWindowLongPtrW(dialog, GWLP_HINSTANCE)));
            return TRUE;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDOK:
                    if (Save(dialog)) DestroyWindow(dialog);
                    return TRUE;
                case IDCANCEL:
                    DestroyWindow(dialog);
                    return TRUE;
                case IDC_ALL_DISPLAYS:
                case IDC_SELECTED_DISPLAYS:
                    UpdateListEnabled(dialog);
                    return TRUE;
                case IDC_HOTKEY_CLEAR:
                    State(dialog).hotkey = {};
                    // Move the focus first: a disabled button cannot give it away.
                    SendMessageW(dialog, WM_NEXTDLGCTL,
                                 reinterpret_cast<WPARAM>(GetDlgItem(dialog, IDC_HOTKEY)), TRUE);
                    ShowHotkey(dialog);
                    return TRUE;
                case IDC_HOTKEY:
                    if (HIWORD(wParam) == EN_SETFOCUS) State(dialog).host.SuspendHotkey(true);
                    if (HIWORD(wParam) == EN_KILLFOCUS) State(dialog).host.SuspendHotkey(false);
                    return TRUE;
            }
            break;

        case WM_NOTIFY: {
            const auto* header = reinterpret_cast<const NMHDR*>(lParam);
            if (header->idFrom == IDC_DISPLAY_LIST && header->code == LVN_ITEMCHANGED) {
                OnItemChecked(dialog, *reinterpret_cast<const NMLISTVIEW*>(lParam));
            }
            break;
        }

        case WM_DPICHANGED:
            // The dialog manager resizes the list after this message.
            PostMessageW(dialog, WM_APP_LAYOUT, 0, 0);
            break;

        case WM_APP_LAYOUT:
            LayoutColumns(dialog);
            return TRUE;

        case WM_APP_REFRESH:
            FillDisplays(dialog);
            return TRUE;

        case WM_NCDESTROY: {
            const std::unique_ptr<DialogState> state(&State(dialog));
            SetWindowLongPtrW(dialog, DWLP_USER, 0);
            state->host.SuspendHotkey(false);
            break;
        }
    }
    return FALSE;
}

}  // namespace

HWND CreateSettingsDialog(HINSTANCE instance, SettingsHost& host) {
    auto* state = new DialogState{host, {}, {}, {}, false};
    const HWND dialog = CreateDialogParamW(instance, MAKEINTRESOURCEW(IDD_SETTINGS), nullptr,
                                           DialogProc, reinterpret_cast<LPARAM>(state));
    if (!dialog) delete state;
    return dialog;
}

void RefreshSettingsDialog(HWND dialog) {
    PostMessageW(dialog, WM_APP_REFRESH, 0, 0);
}
