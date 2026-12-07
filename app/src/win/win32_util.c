#include "win32_util.h"

#include <windows.h>

UINT
sc_win32_get_dpi(HWND window) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    typedef UINT (WINAPI *GetDpiForWindowFn)(HWND);
    GetDpiForWindowFn get_dpi = user32
        ? (GetDpiForWindowFn) GetProcAddress(user32, "GetDpiForWindow") : NULL;
    return get_dpi ? get_dpi(window) : 96;
}

int
sc_win32_scale(int value, UINT dpi) {
    return MulDiv(value, (int) dpi, 96);
}

int
sc_win32_get_metric_for_dpi(int metric, UINT dpi) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    typedef int (WINAPI *GetSystemMetricsForDpiFn)(int, UINT);
    GetSystemMetricsForDpiFn get_metric = user32
        ? (GetSystemMetricsForDpiFn) GetProcAddress(user32,
            "GetSystemMetricsForDpi") : NULL;
    if (get_metric) {
        return get_metric(metric, dpi);
    }
    return MulDiv(GetSystemMetrics(metric), (int) dpi, 96);
}