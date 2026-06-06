#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>

#ifndef _MSC_VER
#pragma GCC diagnostic ignored "-Wunknown-pragmas"
#define IDC_ARROW_W  reinterpret_cast<LPCWSTR>(IDC_ARROW)
#define IDI_APP_W    reinterpret_cast<LPCWSTR>(IDI_APPLICATION)
#else
#define IDC_ARROW_W  IDC_ARROW
#define IDI_APP_W    IDI_APPLICATION
#endif

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "comctl32.lib")

#include <string>
#include <vector>
#include <algorithm>
#include <cstdio>

#ifndef PROCESS_PER_MONITOR_DPI_AWARE
#define PROCESS_PER_MONITOR_DPI_AWARE 2
#endif
#ifndef _DPI_AWARENESS_CONTEXTS_
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ((DPI_AWARENESS_CONTEXT)-4)
#endif

//--- Shortcut config ---------------------------------------------------------

struct ShortcutConfig {
    UINT mod = 0; // MOD_CONTROL|MOD_SHIFT|MOD_ALT|MOD_WIN (user-visible modifiers)
    UINT vk  = 0; // virtual key code

    ShortcutConfig() = default;
    ShortcutConfig(UINT m, UINT k) : mod(m), vk(k) {}

    UINT RegMod() const { return mod | MOD_NOREPEAT; }

    std::wstring ToString() const {
        if (vk == 0) return L"(未设置)";
        std::wstring s;
        if (mod & MOD_CONTROL) s += L"Ctrl+";
        if (mod & MOD_SHIFT)   s += L"Shift+";
        if (mod & MOD_ALT)     s += L"Alt+";
        if (mod & MOD_WIN)     s += L"Win+";
        s += KeyName(vk);
        return s;
    }

private:
    static std::wstring KeyName(UINT vk) {
        if (vk >= 'A' && vk <= 'Z') return std::wstring(1, static_cast<wchar_t>(vk));
        if (vk >= '0' && vk <= '9') return std::wstring(1, static_cast<wchar_t>(vk));
        if (vk >= VK_F1 && vk <= VK_F24) {
            wchar_t b[8]; swprintf(b, 8, L"F%d", vk - VK_F1 + 1); return b;
        }
        switch (vk) {
        case VK_SPACE:  return L"Space";
        case VK_RETURN: return L"Enter";
        case VK_TAB:    return L"Tab";
        case VK_ESCAPE: return L"Esc";
        case VK_BACK:   return L"Backspace";
        case VK_DELETE: return L"Del";
        case VK_INSERT: return L"Ins";
        case VK_HOME:   return L"Home";
        case VK_END:    return L"End";
        case VK_PRIOR:  return L"PgUp";
        case VK_NEXT:   return L"PgDn";
        case VK_LEFT:   return L"Left";
        case VK_RIGHT:  return L"Right";
        case VK_UP:     return L"Up";
        case VK_DOWN:   return L"Down";
        case VK_OEM_COMMA:  return L",";
        case VK_OEM_PERIOD: return L".";
        case VK_OEM_MINUS:  return L"-";
        case VK_OEM_PLUS:   return L"=";
        default: break;
        }
        LONG sc = static_cast<LONG>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
        if (vk == VK_INSERT || vk == VK_DELETE || vk == VK_HOME || vk == VK_END ||
            vk == VK_PRIOR || vk == VK_NEXT || vk == VK_LEFT || vk == VK_RIGHT ||
            vk == VK_UP || vk == VK_DOWN || vk == VK_DIVIDE || vk == VK_NUMLOCK)
            sc |= 0x100;
        LONG lp = sc << 16;
        wchar_t b[64];
        if (GetKeyNameTextW(lp, b, 64)) return b;
        wchar_t b2[16]; swprintf(b2, 16, L"VK%u", vk); return b2;
    }
};

//--- DPI, dark titlebar, icon ------------------------------------------------

void InitDpiAwareness() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        typedef BOOL (WINAPI *Fn)(DPI_AWARENESS_CONTEXT);
        auto p = reinterpret_cast<Fn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        if (p) { p(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); return; }
    }
    HMODULE shcore = LoadLibraryW(L"shcore.dll");
    if (shcore) {
        typedef HRESULT (WINAPI *Fn)(int);
        auto p = reinterpret_cast<Fn>(GetProcAddress(shcore, "SetProcessDpiAwareness"));
        if (p) { p(PROCESS_PER_MONITOR_DPI_AWARE); FreeLibrary(shcore); return; }
        FreeLibrary(shcore);
    }
    SetProcessDPIAware();
}

void EnableDarkTitlebar(HWND hwnd) {
    BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
}

HICON CreateAppIcon(int size) {
    HDC screen = GetDC(nullptr);
    HDC memDC = CreateCompatibleDC(screen);
    HBITMAP colorBmp = CreateCompatibleBitmap(screen, size, size);
    HBITMAP maskBmp = CreateBitmap(size, size, 1, 1, nullptr);
    ReleaseDC(nullptr, screen);

    auto oldColor = SelectObject(memDC, colorBmp);
    RECT r{0, 0, size, size};
    HBRUSH bg = CreateSolidBrush(RGB(28, 28, 30));
    FillRect(memDC, &r, bg);
    DeleteObject(bg);

    int cx = size / 2, cy = size / 2, rOuter = size / 3 + 1;
    HBRUSH lens = CreateSolidBrush(RGB(66, 133, 244));
    SelectObject(memDC, lens);
    Ellipse(memDC, cx - rOuter, cy - rOuter, cx + rOuter, cy + rOuter);
    DeleteObject(lens);

    int rInner = rOuter - size / 12;
    HBRUSH hi = CreateSolidBrush(RGB(110, 160, 245));
    SelectObject(memDC, hi);
    Ellipse(memDC, cx - rInner + size / 16, cy - rInner + size / 16,
            cx + rInner - size / 16, cy + rInner - size / 16);
    DeleteObject(hi);

    int rPupil = rInner * 2 / 3;
    HBRUSH pupil = CreateSolidBrush(RGB(28, 28, 30));
    SelectObject(memDC, pupil);
    Ellipse(memDC, cx - rPupil, cy - rPupil, cx + rPupil, cy + rPupil);
    DeleteObject(pupil);

    int dotX = cx - rPupil / 2, dotY = cy - rPupil / 2, dotR = size / 14;
    HBRUSH dot = CreateSolidBrush(RGB(200, 220, 255));
    SelectObject(memDC, dot);
    Ellipse(memDC, dotX - dotR, dotY - dotR, dotX + dotR, dotY + dotR);
    DeleteObject(dot);

    SelectObject(memDC, oldColor);

    HDC maskDC = CreateCompatibleDC(nullptr);
    auto oldMask = SelectObject(maskDC, maskBmp);
    HBRUSH maskBr = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(maskDC, &r, maskBr);
    DeleteObject(maskBr);
    SelectObject(maskDC, oldMask);
    DeleteDC(maskDC);

    ICONINFO ii{};
    ii.fIcon = TRUE;
    ii.hbmColor = colorBmp;
    ii.hbmMask = maskBmp;
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(colorBmp);
    DeleteObject(maskBmp);
    DeleteDC(memDC);
    return icon;
}

namespace {

constexpr wchar_t kClassName[]     = L"MiniPreview";
constexpr wchar_t kPickerClass[]   = L"MiniPreviewPicker";
constexpr wchar_t kSettingsClass[] = L"MiniPreviewSettings";

constexpr int kHotIdPickWindow = 1;
constexpr int kHotIdToggleTop  = 2;
constexpr int kHotIdHideFrame  = 3;

// menu IDs
constexpr int kMenuPick   = 1;
constexpr int kMenuTop    = 2;
constexpr int kMenuFrame  = 3;
constexpr int kMenuPip    = 4;
constexpr int kMenuShorts = 5;
constexpr int kMenuQuit   = 9;

constexpr int kDefaultWidth  = 400;
constexpr int kDefaultHeight = 300;
constexpr int kMinWidth  = 80;
constexpr int kMinHeight = 60;

constexpr UINT kTrayMsg    = WM_APP + 1;
constexpr UINT kTrayIconId = 1001;

constexpr COLORREF kBgDark   = RGB(18, 18, 20);
constexpr COLORREF kTextDim  = RGB(120, 120, 128);
constexpr COLORREF kTextMain = RGB(220, 220, 228);

// settings dialog controls
constexpr int kBtnPick  = 200;
constexpr int kBtnTop   = 201;
constexpr int kBtnFrame = 202;
constexpr int kBtnReset = 210;

//-----------------------------------------------------------------------------
// global state
//-----------------------------------------------------------------------------

constexpr wchar_t kConfigFile[] = L"MiniPreview.ini";

// hotkey recording (settings dialog)
ShortcutConfig* g_recording  = nullptr;
ShortcutConfig  g_tempPick{MOD_CONTROL | MOD_SHIFT, 'P'};
ShortcutConfig  g_tempTop{MOD_CONTROL | MOD_SHIFT, 'T'};
ShortcutConfig  g_tempFrame{MOD_CONTROL | MOD_SHIFT, 'H'};
HWND g_setWnd  = nullptr;
HWND g_btnPick  = nullptr;
HWND g_btnTop   = nullptr;
HWND g_btnFrame = nullptr;

struct State {
    HWND mainWnd     = nullptr;
    HWND targetWnd   = nullptr;
    HTHUMBNAIL thumbnail = nullptr;
    SIZE srcSize{};
    bool topMost    = true;
    bool hideFrame  = true;
    int  opacity    = 100;
    HICON appIcon   = nullptr;

    ShortcutConfig pickShortcut{MOD_CONTROL | MOD_SHIFT, 'P'};
    ShortcutConfig topShortcut{MOD_CONTROL | MOD_SHIFT, 'T'};
    ShortcutConfig frameShortcut{MOD_CONTROL | MOD_SHIFT, 'H'};
} g;

// forward decls
void UpdateThumbnail(HWND hwnd);
void RegisterTarget();
void SaveConfig();
void ReregisterHotKeys(HWND hwnd);
LRESULT CALLBACK SettingsWndProc(HWND, UINT, WPARAM, LPARAM);

//-----------------------------------------------------------------------------
// config persistence
//-----------------------------------------------------------------------------

std::wstring GetConfigPath() {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring s(path);
    auto pos = s.rfind(L'\\');
    if (pos != std::wstring::npos) s.replace(pos + 1, std::wstring::npos, kConfigFile);
    return s;
}

void LoadConfig() {
    auto cfg = GetConfigPath();
    g.topMost   = GetPrivateProfileIntW(L"Settings", L"TopMost",   1, cfg.c_str()) != 0;
    g.hideFrame = GetPrivateProfileIntW(L"Settings", L"HideFrame", 1, cfg.c_str()) != 0;
    g.opacity   = GetPrivateProfileIntW(L"Settings", L"Opacity",   100, cfg.c_str());
    if (g.opacity < 10)  g.opacity = 100;
    if (g.opacity > 100) g.opacity = 100;

    auto readSc = [&](const wchar_t* key, ShortcutConfig& sc) {
        wchar_t mk[64], vk[64];
        swprintf(mk, 64, L"%sMod", key);
        swprintf(vk, 64, L"%sKey", key);
        UINT m = GetPrivateProfileIntW(L"Shortcuts", mk, 0xFFFFFFFF, cfg.c_str());
        UINT k = GetPrivateProfileIntW(L"Shortcuts", vk, 0xFFFFFFFF, cfg.c_str());
        if (m != 0xFFFFFFFF && k != 0xFFFFFFFF && k != 0) { sc.mod = m; sc.vk = k; }
    };
    readSc(L"PickWindow", g.pickShortcut);
    readSc(L"ToggleTop",  g.topShortcut);
    readSc(L"HideFrame",  g.frameShortcut);
}

void SaveConfig() {
    auto cfg = GetConfigPath();
    wchar_t buf[32];
    swprintf(buf, 32, L"%d", g.topMost ? 1 : 0);
    WritePrivateProfileStringW(L"Settings", L"TopMost", buf, cfg.c_str());
    swprintf(buf, 32, L"%d", g.hideFrame ? 1 : 0);
    WritePrivateProfileStringW(L"Settings", L"HideFrame", buf, cfg.c_str());
    swprintf(buf, 32, L"%d", g.opacity);
    WritePrivateProfileStringW(L"Settings", L"Opacity", buf, cfg.c_str());

    auto writeSc = [&](const wchar_t* key, const ShortcutConfig& sc) {
        wchar_t mk[64], vk[64];
        swprintf(mk, 64, L"%sMod", key);
        swprintf(vk, 64, L"%sKey", key);
        swprintf(buf, 32, L"%u", sc.mod);
        WritePrivateProfileStringW(L"Shortcuts", mk, buf, cfg.c_str());
        swprintf(buf, 32, L"%u", sc.vk);
        WritePrivateProfileStringW(L"Shortcuts", vk, buf, cfg.c_str());
    };
    writeSc(L"PickWindow", g.pickShortcut);
    writeSc(L"ToggleTop",  g.topShortcut);
    writeSc(L"HideFrame",  g.frameShortcut);
}

//-----------------------------------------------------------------------------
// helpers
//-----------------------------------------------------------------------------

bool IsValidTarget(HWND hwnd) {
    if (!hwnd || hwnd == g.mainWnd || !IsWindow(hwnd) || !IsWindowVisible(hwnd))
        return false;
    if ((GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) != 0)
        return false;
    wchar_t cls[64];
    GetClassNameW(hwnd, cls, 63);
    if (wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0 ||
        wcscmp(cls, L"Shell_TrayWnd") == 0 || wcscmp(cls, L"Button") == 0)
        return false;
    return true;
}

void SetCaption(HWND hwnd) {
    std::wstring title = L"Mini Preview";
    if (g.targetWnd && IsWindow(g.targetWnd)) {
        wchar_t t[256] = {};
        if (GetWindowTextW(g.targetWnd, t, 255) && t[0])
            title += L" - " + std::wstring(t);
    }
    SetWindowTextW(hwnd, title.c_str());
}

//-----------------------------------------------------------------------------
// tray icon
//-----------------------------------------------------------------------------

NOTIFYICONDATAW g_nid{};

void CreateTrayIcon(HWND hwnd) {
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = hwnd;
    g_nid.uID = kTrayIconId;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = kTrayMsg;
    g_nid.hIcon = g.appIcon;
    wcscpy(g_nid.szTip, L"Mini Preview");
    Shell_NotifyIconW(NIM_ADD, &g_nid);
}

void RemoveTrayIcon() {
    Shell_NotifyIconW(NIM_DELETE, &g_nid);
}

void ShowTrayMenu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, kMenuPick, L"选择窗口...");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (g.topMost   ? MF_CHECKED : 0), kMenuTop, L"置顶");
    AppendMenuW(menu, MF_STRING | (g.hideFrame ? MF_CHECKED : 0), kMenuFrame, L"无边框");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuShorts, L"快捷键设置...");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuQuit, L"退出");
    POINT pt; GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTALIGN | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

void ShowContextMenu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, kMenuPick, L"选择窗口...");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (g.topMost   ? MF_CHECKED : 0), kMenuTop, L"置顶");
    AppendMenuW(menu, MF_STRING | (g.hideFrame ? MF_CHECKED : 0), kMenuFrame, L"无边框");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuPip, L"画中画模式 (置顶+无边框)");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuShorts, L"快捷键设置...");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kMenuQuit, L"退出");
    POINT pt; GetCursorPos(&pt);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
}

//-----------------------------------------------------------------------------
// window picker
//-----------------------------------------------------------------------------

HWND g_pickWnd    = nullptr;
HWND g_pickList   = nullptr;
HWND g_pickSearch = nullptr;
std::vector<HWND>        g_pickWindows;
std::vector<std::wstring> g_pickTitles;

void Picker_Refresh(const wchar_t* filter) {
    SendMessageW(g_pickList, LB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < g_pickTitles.size(); ++i) {
        if (!filter || !filter[0]) {
            int idx = static_cast<int>(SendMessageW(g_pickList, LB_ADDSTRING, 0,
                               reinterpret_cast<LPARAM>(g_pickTitles[i].c_str())));
            SendMessageW(g_pickList, LB_SETITEMDATA, idx, static_cast<LPARAM>(i));
        } else {
            std::wstring tl(g_pickTitles[i]), fl(filter);
            std::transform(tl.begin(), tl.end(), tl.begin(), ::towlower);
            std::transform(fl.begin(), fl.end(), fl.begin(), ::towlower);
            if (tl.find(fl) != std::wstring::npos) {
                int idx = static_cast<int>(SendMessageW(g_pickList, LB_ADDSTRING, 0,
                                   reinterpret_cast<LPARAM>(g_pickTitles[i].c_str())));
                SendMessageW(g_pickList, LB_SETITEMDATA, idx, static_cast<LPARAM>(i));
            }
        }
    }
}

void Picker_Confirm() {
    int sel = static_cast<int>(SendMessageW(g_pickList, LB_GETCURSEL, 0, 0));
    if (sel >= 0) {
        LRESULT data = SendMessageW(g_pickList, LB_GETITEMDATA, sel, 0);
        if (data != LB_ERR) {
            int idx = static_cast<int>(data);
            if (idx >= 0 && idx < static_cast<int>(g_pickWindows.size())) {
                g.targetWnd = g_pickWindows[idx];
                RegisterTarget();
            }
        }
    }
    DestroyWindow(g_pickWnd);
}

LRESULT CALLBACK PickerWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HINSTANCE hi = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE));

        g_pickSearch = CreateWindowExW(
            0, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            10, 10, 280, 23, hwnd, reinterpret_cast<HMENU>(100), hi, nullptr);
        SendMessageW(g_pickSearch, WM_SETFONT,
                     reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);

        g_pickList = CreateWindowExW(
            0, L"LISTBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
            10, 40, 280, 200, hwnd, reinterpret_cast<HMENU>(101), hi, nullptr);
        SendMessageW(g_pickList, WM_SETFONT,
                     reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);

        CreateWindowExW(0, L"BUTTON", L"确定",
                        WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                        80, 248, 80, 25, hwnd, reinterpret_cast<HMENU>(IDOK), hi, nullptr);
        CreateWindowExW(0, L"BUTTON", L"取消",
                        WS_CHILD | WS_VISIBLE,
                        170, 248, 80, 25, hwnd, reinterpret_cast<HMENU>(IDCANCEL), hi, nullptr);

        g_pickWindows.clear();
        g_pickTitles.clear();
        HWND h = GetTopWindow(nullptr);
        while (h) {
            if (IsValidTarget(h)) {
                wchar_t t[256] = {};
                GetWindowTextW(h, t, 255);
                g_pickWindows.push_back(h);
                g_pickTitles.push_back(t[0] ? t : L"(无标题)");
            }
            h = GetNextWindow(h, GW_HWNDNEXT);
        }
        Picker_Refresh(nullptr);
        SetFocus(g_pickSearch);
        return 0;
    }

    case WM_COMMAND: {
        WORD id = LOWORD(wParam), code = HIWORD(wParam);
        if (id == 100 && code == EN_CHANGE) {
            wchar_t filter[256] = {};
            GetWindowTextW(g_pickSearch, filter, 255);
            Picker_Refresh(filter);
        }
        if (id == 101 && code == LBN_DBLCLK) Picker_Confirm();
        if (id == IDOK)    Picker_Confirm();
        if (id == IDCANCEL) DestroyWindow(hwnd);
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        g_pickWnd    = nullptr;
        g_pickList   = nullptr;
        g_pickSearch = nullptr;
        g_pickWindows.clear();
        g_pickTitles.clear();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

HWND CreatePicker(HINSTANCE hInst, HWND) {
    if (g_pickWnd && IsWindow(g_pickWnd)) {
        SetForegroundWindow(g_pickWnd);
        return g_pickWnd;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInst;
    wc.lpfnWndProc = PickerWndProc;
    wc.lpszClassName = kPickerClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW_W);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);

    if (!GetClassInfoExW(hInst, kPickerClass, &wc))
        RegisterClassExW(&wc);

    g_pickWnd = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        kPickerClass, L"选择预览窗口",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 310, 350,
        nullptr, nullptr, hInst, nullptr);

    if (g_pickWnd) {
        RECT mr{}; GetWindowRect(g_pickWnd, &mr);
        int w = mr.right - mr.left, h = mr.bottom - mr.top;
        int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
        SetWindowPos(g_pickWnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        ShowWindow(g_pickWnd, SW_SHOW);
        SetForegroundWindow(g_pickWnd);
    }
    return g_pickWnd;
}

//-----------------------------------------------------------------------------
// shortcut settings window
//-----------------------------------------------------------------------------

void UpdateScButton(HWND btn, const ShortcutConfig& sc) {
    SetWindowTextW(btn, sc.ToString().c_str());
}

void RefreshScButtons() {
    UpdateScButton(g_btnPick,  g_tempPick);
    UpdateScButton(g_btnTop,   g_tempTop);
    UpdateScButton(g_btnFrame, g_tempFrame);
}

LRESULT CALLBACK SettingsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HINSTANCE hi = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE));
        g_setWnd = hwnd;
        g_recording = nullptr;
        g_tempPick  = g.pickShortcut;
        g_tempTop   = g.topShortcut;
        g_tempFrame = g.frameShortcut;

        auto mkLabel = [&](const wchar_t* text, int y) -> HWND {
            HWND ctl = CreateWindowExW(0, L"STATIC", text,
                WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                14, y, 90, 25, hwnd, nullptr, hi, nullptr);
            SendMessageW(ctl, WM_SETFONT,
                         reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
            return ctl;
        };
        mkLabel(L"选择窗口：", 15);
        mkLabel(L"切换置顶：", 52);
        mkLabel(L"切换边框：", 89);

        auto mkBtn = [&](int id, int y, const ShortcutConfig& sc) -> HWND {
            HWND btn = CreateWindowExW(0, L"BUTTON", sc.ToString().c_str(),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                110, y, 210, 25, hwnd, reinterpret_cast<HMENU>(id), hi, nullptr);
            SendMessageW(btn, WM_SETFONT,
                         reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
            return btn;
        };
        g_btnPick  = mkBtn(kBtnPick,  13, g_tempPick);
        g_btnTop   = mkBtn(kBtnTop,   50, g_tempTop);
        g_btnFrame = mkBtn(kBtnFrame, 87, g_tempFrame);

        CreateWindowExW(0, L"BUTTON", L"恢复默认",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            62, 136, 90, 28, hwnd, reinterpret_cast<HMENU>(kBtnReset), hi, nullptr);
        CreateWindowExW(0, L"BUTTON", L"确定",
            WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            178, 136, 90, 28, hwnd, reinterpret_cast<HMENU>(IDOK), hi, nullptr);

        HWND hint = CreateWindowExW(0, L"STATIC",
            L"点击快捷键按钮后，按下新组合键修改（Esc 取消）",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            10, 178, 310, 20, hwnd, nullptr, hi, nullptr);
        SendMessageW(hint, WM_SETFONT,
                     reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        return 0;
    }

    case WM_COMMAND: {
        WORD id = LOWORD(wParam);
        if (id == IDOK) {
            g.pickShortcut  = g_tempPick;
            g.topShortcut   = g_tempTop;
            g.frameShortcut = g_tempFrame;
            SaveConfig();
            ReregisterHotKeys(g.mainWnd);
            DestroyWindow(hwnd);
        } else if (id == IDCANCEL) {
            DestroyWindow(hwnd);
        } else if (id == kBtnReset) {
            g_tempPick  = ShortcutConfig{MOD_CONTROL | MOD_SHIFT, 'P'};
            g_tempTop   = ShortcutConfig{MOD_CONTROL | MOD_SHIFT, 'T'};
            g_tempFrame = ShortcutConfig{MOD_CONTROL | MOD_SHIFT, 'H'};
            g_recording = nullptr;
            RefreshScButtons();
        } else if (id >= kBtnPick && id <= kBtnFrame) {
            ShortcutConfig* target = nullptr;
            HWND btn = nullptr;
            if      (id == kBtnPick)  { target = &g_tempPick;  btn = g_btnPick;  }
            else if (id == kBtnTop)   { target = &g_tempTop;   btn = g_btnTop;   }
            else if (id == kBtnFrame) { target = &g_tempFrame; btn = g_btnFrame; }
            if (target) {
                g_recording = target;
                SetWindowTextW(btn, L"请按下组合键...");
                SetFocus(hwnd);
            }
        }
        return 0;
    }

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (g_recording) {
            UINT vk = static_cast<UINT>(wParam);
            // ignore pure modifier keys
            if (vk == VK_CONTROL || vk == VK_SHIFT || vk == VK_MENU ||
                vk == VK_LWIN || vk == VK_RWIN || vk == VK_CAPITAL)
                return 0;
            // Escape cancels
            if (vk == VK_ESCAPE) {
                g_recording = nullptr;
                RefreshScButtons();
                return 0;
            }
            // capture modifiers currently held
            UINT mod = 0;
            if (GetKeyState(VK_CONTROL) & 0x8000) mod |= MOD_CONTROL;
            if (GetKeyState(VK_SHIFT)   & 0x8000) mod |= MOD_SHIFT;
            if (GetKeyState(VK_MENU)    & 0x8000) mod |= MOD_ALT;
            if ((GetKeyState(VK_LWIN) & 0x8000) || (GetKeyState(VK_RWIN) & 0x8000))
                mod |= MOD_WIN;

            g_recording->mod = mod;
            g_recording->vk = vk;
            g_recording = nullptr;
            RefreshScButtons();
        }
        return 0;

    case WM_LBUTTONDOWN:
        // clicking outside a recording button cancels recording
        if (g_recording) {
            g_recording = nullptr;
            RefreshScButtons();
        }
        return 0;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        g_setWnd   = nullptr;
        g_btnPick  = nullptr;
        g_btnTop   = nullptr;
        g_btnFrame = nullptr;
        g_recording = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

HWND CreateSettingsWindow(HINSTANCE hInst) {
    if (g_setWnd && IsWindow(g_setWnd)) {
        SetForegroundWindow(g_setWnd);
        return g_setWnd;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInst;
    wc.lpfnWndProc = SettingsWndProc;
    wc.lpszClassName = kSettingsClass;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW_W);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);

    if (!GetClassInfoExW(hInst, kSettingsClass, &wc))
        RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        kSettingsClass, L"快捷键设置",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 340, 260,
        nullptr, nullptr, hInst, nullptr);

    if (hwnd) {
        RECT mr{}; GetWindowRect(hwnd, &mr);
        int w = mr.right - mr.left, h = mr.bottom - mr.top;
        int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
        SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        ShowWindow(hwnd, SW_SHOW);
        SetForegroundWindow(hwnd);
    }
    return hwnd;
}

//-----------------------------------------------------------------------------
// thumbnail management
//-----------------------------------------------------------------------------

void ClearThumbnail() {
    if (g.thumbnail) {
        DwmUnregisterThumbnail(g.thumbnail);
        g.thumbnail = nullptr;
    }
    g.srcSize = {};
}

void UpdateThumbnail(HWND hwnd) {
    if (!g.thumbnail) return;
    RECT client{};
    GetClientRect(hwnd, &client);
    int w = client.right - client.left, h = client.bottom - client.top;
    if (w <= 0 || h <= 0 || g.srcSize.cx <= 0 || g.srcSize.cy <= 0) return;

    double srcAspect = static_cast<double>(g.srcSize.cx) / g.srcSize.cy;
    double dstAspect = static_cast<double>(w) / h;
    RECT dest{};
    if (dstAspect > srcAspect) {
        int drawW = static_cast<int>(h * srcAspect);
        dest = {(w - drawW) / 2, 0, (w - drawW) / 2 + drawW, h};
    } else {
        int drawH = static_cast<int>(w / srcAspect);
        dest = {0, (h - drawH) / 2, w, (h - drawH) / 2 + drawH};
    }

    DWM_THUMBNAIL_PROPERTIES props{};
    props.dwFlags = DWM_TNP_RECTDESTINATION | DWM_TNP_VISIBLE |
                    DWM_TNP_OPACITY | DWM_TNP_SOURCECLIENTAREAONLY;
    props.rcDestination = dest;
    props.fVisible = TRUE;
    props.opacity = static_cast<BYTE>(g.opacity * 255 / 100);
    props.fSourceClientAreaOnly = TRUE;
    DwmUpdateThumbnailProperties(g.thumbnail, &props);
}

void RegisterTarget() {
    if (!IsValidTarget(g.targetWnd)) {
        ClearThumbnail();
        return;
    }
    ClearThumbnail();
    if (FAILED(DwmRegisterThumbnail(g.mainWnd, g.targetWnd, &g.thumbnail))) {
        g.thumbnail = nullptr;
        return;
    }
    DwmQueryThumbnailSourceSize(g.thumbnail, &g.srcSize);
    UpdateThumbnail(g.mainWnd);
    SetCaption(g.mainWnd);
    InvalidateRect(g.mainWnd, nullptr, TRUE);
}

void PickWindowUnderCursor() {
    POINT pt{};
    if (!GetCursorPos(&pt)) return;
    HWND hovered = WindowFromPoint(pt);
    if (!hovered) return;
    HWND root = GetAncestor(hovered, GA_ROOT);
    if (!root || !IsValidTarget(root)) return;
    g.targetWnd = root;
    RegisterTarget();
}

//-----------------------------------------------------------------------------
// hotkey management
//-----------------------------------------------------------------------------

void ReregisterHotKeys(HWND hwnd) {
    UnregisterHotKey(hwnd, kHotIdPickWindow);
    UnregisterHotKey(hwnd, kHotIdToggleTop);
    UnregisterHotKey(hwnd, kHotIdHideFrame);
    if (g.pickShortcut.vk)
        RegisterHotKey(hwnd, kHotIdPickWindow, g.pickShortcut.RegMod(), g.pickShortcut.vk);
    if (g.topShortcut.vk)
        RegisterHotKey(hwnd, kHotIdToggleTop,  g.topShortcut.RegMod(),  g.topShortcut.vk);
    if (g.frameShortcut.vk)
        RegisterHotKey(hwnd, kHotIdHideFrame,  g.frameShortcut.RegMod(), g.frameShortcut.vk);
}

//-----------------------------------------------------------------------------
// frame style
//-----------------------------------------------------------------------------

void ApplyFrameStyle(HWND hwnd) {
    LONG style = GetWindowLongW(hwnd, GWL_STYLE);
    if (g.hideFrame) {
        style &= ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    } else {
        style |= WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX;
    }
    SetWindowLongW(hwnd, GWL_STYLE, style);
    SetWindowPos(hwnd, g.topMost ? HWND_TOPMOST : HWND_NOTOPMOST,
                 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

//-----------------------------------------------------------------------------
// menu command handling
//-----------------------------------------------------------------------------

void HandleMenuCommand(HWND hwnd, int id) {
    HINSTANCE hi = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE));
    switch (id) {
    case kMenuPick:
        CreatePicker(hi, hwnd);
        break;
    case kMenuTop:
        g.topMost = !g.topMost;
        SetWindowPos(hwnd, g.topMost ? HWND_TOPMOST : HWND_NOTOPMOST,
                     0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        SaveConfig();
        break;
    case kMenuFrame:
        g.hideFrame = !g.hideFrame;
        ApplyFrameStyle(hwnd);
        SaveConfig();
        break;
    case kMenuPip:
        g.topMost = true; g.hideFrame = true;
        ApplyFrameStyle(hwnd);
        SaveConfig();
        break;
    case kMenuShorts:
        CreateSettingsWindow(hi);
        break;
    case kMenuQuit:
        DestroyWindow(hwnd);
        break;
    }
}

//-----------------------------------------------------------------------------
// main window
//-----------------------------------------------------------------------------

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        LoadConfig();
        ReregisterHotKeys(hwnd);
        ApplyFrameStyle(hwnd);
        CreateTrayIcon(hwnd);
        SetCaption(hwnd);
        if (!g.hideFrame) EnableDarkTitlebar(hwnd);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        int w = rc.right - rc.left, h = rc.bottom - rc.top;

        if (!g.thumbnail) {
            HBRUSH brBg = CreateSolidBrush(kBgDark);
            FillRect(hdc, &rc, brBg);
            DeleteObject(brBg);

            if (g.appIcon) {
                DrawIconEx(hdc, (w - 64) / 2, h / 2 - 84,
                           g.appIcon, 64, 64, 0, nullptr, DI_NORMAL);
            }

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, kTextMain);
            HFONT bigFont = CreateFontW(28, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            auto oldFont = SelectObject(hdc, bigFont);
            RECT tr = rc;
            tr.top = h / 2 - 14;
            DrawTextW(hdc, L"没有预览目标", -1, &tr,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(hdc, oldFont);
            DeleteObject(bigFont);

            SetTextColor(hdc, kTextDim);
            HFONT smallFont = CreateFontW(22, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            SelectObject(hdc, smallFont);
            RECT hr = rc;
            hr.top = h / 2 + 28; hr.bottom = hr.top + 26;

            std::wstring line1 = g.pickShortcut.ToString() + L"  选择鼠标下的窗口";
            DrawTextW(hdc, line1.c_str(), -1, &hr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            hr.top += 28; hr.bottom += 28;
            DrawTextW(hdc, L"右键打开功能菜单", -1, &hr,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            hr.top += 28; hr.bottom += 28;
            SetTextColor(hdc, RGB(80, 80, 86));
            DrawTextW(hdc, L"画中画 · 实时预览 · 点击穿透", -1, &hr,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(hdc, oldFont);
            DeleteObject(smallFont);
        } else {
            HBRUSH brBg = CreateSolidBrush(kBgDark);
            FillRect(hdc, &rc, brBg);
            DeleteObject(brBg);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_SIZE:
        UpdateThumbnail(hwnd);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_MOUSEWHEEL: {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (ctrl) {
            RECT rw; GetWindowRect(hwnd, &rw);
            int nw = (rw.right - rw.left) + (delta > 0 ? 20 : -20);
            nw = std::max(kMinWidth, nw);
            SetWindowPos(hwnd, nullptr, 0, 0, nw,
                         nw * kDefaultHeight / kDefaultWidth,
                         SWP_NOMOVE | SWP_NOZORDER);
        } else {
            g.opacity += (delta > 0) ? 5 : -5;
            if (g.opacity < 10) g.opacity = 10;
            if (g.opacity > 100) g.opacity = 100;
            UpdateThumbnail(hwnd);
            SaveConfig();
        }
        return 0;
    }

    case WM_HOTKEY: {
        if (g_setWnd && IsWindow(g_setWnd)) return 0; // suppress when settings is open
        if (wParam == kHotIdPickWindow) PickWindowUnderCursor();
        else if (wParam == kHotIdToggleTop) {
            g.topMost = !g.topMost;
            SetWindowPos(hwnd, g.topMost ? HWND_TOPMOST : HWND_NOTOPMOST,
                         0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            SaveConfig();
        } else if (wParam == kHotIdHideFrame) {
            g.hideFrame = !g.hideFrame;
            ApplyFrameStyle(hwnd);
            SaveConfig();
        }
        return 0;
    }

    case WM_CONTEXTMENU:
    case WM_NCRBUTTONUP:
        if (msg == WM_NCRBUTTONUP && !g.hideFrame) break;
        ShowContextMenu(hwnd);
        return 0;

    case WM_COMMAND:
        HandleMenuCommand(hwnd, LOWORD(wParam));
        return 0;

    case kTrayMsg:
        if (LOWORD(lParam) == WM_RBUTTONUP) ShowTrayMenu(hwnd);
        else if (LOWORD(lParam) == WM_LBUTTONDBLCLK)
            ShowWindow(hwnd, IsWindowVisible(hwnd) ? SW_HIDE : SW_SHOW);
        return 0;

    case WM_NCHITTEST: {
        if (!g.hideFrame) break;
        LRESULT hit = DefWindowProcW(hwnd, msg, wParam, lParam);
        if (hit == HTCLIENT) {
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            RECT rw; GetWindowRect(hwnd, &rw);
            int border = 6;
            if (pt.y <= rw.top + border) {
                if (pt.x <= rw.left + border) return HTTOPLEFT;
                if (pt.x >= rw.right - border) return HTTOPRIGHT;
                return HTTOP;
            }
            if (pt.y >= rw.bottom - border) {
                if (pt.x <= rw.left + border) return HTBOTTOMLEFT;
                if (pt.x >= rw.right - border) return HTBOTTOMRIGHT;
                return HTBOTTOM;
            }
            if (pt.x <= rw.left + border) return HTLEFT;
            if (pt.x >= rw.right - border) return HTRIGHT;
            return HTCAPTION;
        }
        return hit;
    }

    case WM_DESTROY: {
        UnregisterHotKey(hwnd, kHotIdPickWindow);
        UnregisterHotKey(hwnd, kHotIdToggleTop);
        UnregisterHotKey(hwnd, kHotIdHideFrame);
        ClearThumbnail();
        SaveConfig();
        RemoveTrayIcon();
        WINDOWPLACEMENT wp{ .length = sizeof(wp) };
        GetWindowPlacement(hwnd, &wp);
        auto cfg = GetConfigPath();
        wchar_t buf[32];
        swprintf(buf, 32, L"%d", wp.rcNormalPosition.left);
        WritePrivateProfileStringW(L"Window", L"X", buf, cfg.c_str());
        swprintf(buf, 32, L"%d", wp.rcNormalPosition.top);
        WritePrivateProfileStringW(L"Window", L"Y", buf, cfg.c_str());
        swprintf(buf, 32, L"%d", wp.rcNormalPosition.right - wp.rcNormalPosition.left);
        WritePrivateProfileStringW(L"Window", L"Width", buf, cfg.c_str());
        swprintf(buf, 32, L"%d", wp.rcNormalPosition.bottom - wp.rcNormalPosition.top);
        WritePrivateProfileStringW(L"Window", L"Height", buf, cfg.c_str());
        if (g.appIcon) { DestroyIcon(g.appIcon); g.appIcon = nullptr; }
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

HICON LoadAppIcon() {
    // try res/app.ico relative to exe directory
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dir(exePath);
    dir.erase(dir.rfind(L'\\') + 1);

    std::wstring paths[] = {
        dir + L"res\\app.ico",
        dir + L"app.ico",
        dir + L"..\\res\\app.ico",
    };
    for (const auto& p : paths) {
        HICON h = reinterpret_cast<HICON>(
            LoadImageW(nullptr, p.c_str(), IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE));
        if (h) return h;
    }
    return CreateAppIcon(GetSystemMetrics(SM_CXICON));
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    InitDpiAwareness();
    BOOL dwm = FALSE;
    if (FAILED(DwmIsCompositionEnabled(&dwm)) || !dwm) {
        MessageBoxW(nullptr, L"DWM composition unavailable.", L"Mini Preview", MB_ICONERROR);
        return 1;
    }

    g.appIcon = LoadAppIcon();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInstance;
    wc.lpfnWndProc = WndProc;
    wc.lpszClassName = kClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW_W);
    wc.hbrBackground = CreateSolidBrush(kBgDark);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    if (!RegisterClassExW(&wc)) return 1;

    auto cfg = GetConfigPath();
    int x = GetPrivateProfileIntW(L"Window", L"X", CW_USEDEFAULT, cfg.c_str());
    int y = GetPrivateProfileIntW(L"Window", L"Y", CW_USEDEFAULT, cfg.c_str());
    int width  = GetPrivateProfileIntW(L"Window", L"Width",  kDefaultWidth, cfg.c_str());
    int height = GetPrivateProfileIntW(L"Window", L"Height", kDefaultHeight, cfg.c_str());

    g.mainWnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        kClassName, L"Mini Preview",
        WS_OVERLAPPEDWINDOW,
        x, y, width, height,
        nullptr, nullptr, hInstance, nullptr);
    if (!g.mainWnd) return 1;

    EnableDarkTitlebar(g.mainWnd);
    SendMessageW(g.mainWnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(g.appIcon));
    SendMessageW(g.mainWnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(g.appIcon));
    ShowWindow(g.mainWnd, nCmdShow);
    UpdateWindow(g.mainWnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
        if (g.targetWnd && !g.thumbnail) RegisterTarget();
    }
    return static_cast<int>(msg.wParam);
}
