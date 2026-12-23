// Custom frameless window chrome for Bloodbird on Windows.
// Removes the native caption while keeping DWM shadow, snap, resize and
// maximize behaviour, and exposes the caption actions to the Blood UI.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <stdint.h>
#include <stdbool.h>

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif

static HWND g_hwnd = NULL;
static WNDPROC g_orig_proc = NULL;

// Logical design units. The Blood UI uses the same 1280 x 814.4 layout.
static const float kTitleBarLogical = 30.4f;
static const float kControlsLogical = 105.0f;
static const float kBlankRightLogical = 120.0f;
static const float kSearchLogical = 280.0f;
static const float kLeftInteractiveLogical = 210.0f;
static const float kTargetWidthLogical = 1280.0f;
static const float kTargetHeightLogical = 814.4f;

static float dpi_scale(HWND hwnd) {
    UINT dpi = GetDpiForWindow(hwnd);
    if (dpi < 48u) dpi = 96u;
    return (float)dpi / 96.0f;
}

static LRESULT CALLBACK bloodbird_chrome_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_NCCALCSIZE:
            // Keep the whole rectangle as client area: no native caption strip.
            if (wp) return 0;
            break;
        case WM_NCACTIVATE:
            return TRUE;
        case WM_NCPAINT:
            return 0;
        case WM_NCHITTEST: {
            RECT wr;
            if (!GetWindowRect(hwnd, &wr)) break;
            const int x = GET_X_LPARAM(lp) - wr.left;
            const int y = GET_Y_LPARAM(lp) - wr.top;
            const int w = wr.right - wr.left;
            const int h = wr.bottom - wr.top;
            const float s = dpi_scale(hwnd);
            const bool zoomed = IsZoomed(hwnd) != 0;
            const int border = (int)(6.0f * s);
            if (!zoomed) {
                const bool left = x < border;
                const bool right = x >= w - border;
                const bool top = y < border;
                const bool bottom = y >= h - border;
                if (top && left) return HTTOPLEFT;
                if (top && right) return HTTOPRIGHT;
                if (bottom && left) return HTBOTTOMLEFT;
                if (bottom && right) return HTBOTTOMRIGHT;
                if (left) return HTLEFT;
                if (right) return HTRIGHT;
                if (top) return HTTOP;
                if (bottom) return HTBOTTOM;
            }
            const int title_h = (int)(kTitleBarLogical * s + 0.5f);
            if (y < title_h) {
                const float lx = (float)x / s;
                const float lw = (float)w / s;
                const float controls_left = lw - kControlsLogical;
                const float search_right = controls_left - kBlankRightLogical;
                const float search_left = search_right - kSearchLogical;
                if (lx < kLeftInteractiveLogical) return HTCLIENT;
                if (lx >= controls_left) return HTCLIENT;
                if (lx >= search_left && lx <= search_right) return HTCLIENT;
                return HTCAPTION;
            }
            return HTCLIENT;
        }
        case WM_NCDESTROY:
            if (g_orig_proc) {
                WNDPROC orig = g_orig_proc;
                g_orig_proc = NULL;
                g_hwnd = NULL;
                LRESULT r = CallWindowProcW(orig, hwnd, msg, wp, lp);
                SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)orig);
                return r;
            }
            break;
        default:
            break;
    }
    if (g_orig_proc) return CallWindowProcW(g_orig_proc, hwnd, msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static BOOL CALLBACK find_own_window(HWND hwnd, LPARAM lparam) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId() || !IsWindowVisible(hwnd)) return TRUE;
    wchar_t cls[128];
    if (GetClassNameW(hwnd, cls, 128) > 0 && wcscmp(cls, L"BloodUiWindowClass") == 0) {
        *(HWND *)lparam = hwnd;
        return FALSE;
    }
    return TRUE;
}

uint64_t bloodbird_attach(void) {
    if (g_hwnd && IsWindow(g_hwnd)) {
        return 1uLL;
    }
    HWND hwnd = NULL;
    EnumWindows(find_own_window, (LPARAM)&hwnd);
    if (!hwnd) return 0uLL;
    g_hwnd = hwnd;
    g_orig_proc = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)bloodbird_chrome_proc);
    if (!g_orig_proc) {
        g_hwnd = NULL;
        return 0uLL;
    }
    // Rounded dark corners and a subtle dark DWM frame.
    const DWORD round = DWMWCP_ROUND;
    (void)DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &round, sizeof(round));
    const DWORD border = RGB(0x26, 0x26, 0x26);
    (void)DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR, &border, sizeof(border));
    const BOOL dark = TRUE;
    (void)DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));

    // Resize the now-frameless window to the exact design dimensions.
    const float s = dpi_scale(hwnd);
    RECT wr;
    GetWindowRect(hwnd, &wr);
    const int target_w = (int)(kTargetWidthLogical * s + 0.5f);
    const int target_h = (int)(kTargetHeightLogical * s + 0.5f);
    SetWindowPos(hwnd, NULL, wr.left, wr.top, target_w, target_h,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    return 1uLL;
}

uint64_t bloodbird_minimize(void) {
    if (!g_hwnd || !IsWindow(g_hwnd)) return 0uLL;
    ShowWindow(g_hwnd, SW_MINIMIZE);
    return 1uLL;
}

uint64_t bloodbird_toggle_maximize(void) {
    if (!g_hwnd || !IsWindow(g_hwnd)) return 0uLL;
    ShowWindow(g_hwnd, IsZoomed(g_hwnd) ? SW_RESTORE : SW_MAXIMIZE);
    return 1uLL;
}

uint64_t bloodbird_close(void) {
    if (!g_hwnd || !IsWindow(g_hwnd)) return 0uLL;
    PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
    return 1uLL;
}

uint64_t bloodbird_is_maximized(void) {
    if (!g_hwnd || !IsWindow(g_hwnd)) return 0uLL;
    return IsZoomed(g_hwnd) ? 1uLL : 0uLL;
}

uint64_t bloodbird_drag(void) {
    if (!g_hwnd || !IsWindow(g_hwnd)) return 0uLL;
    ReleaseCapture();
    SendMessageW(g_hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
    return 1uLL;
}
