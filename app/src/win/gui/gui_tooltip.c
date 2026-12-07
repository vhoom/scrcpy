#include "gui_tooltip.h"

#include <commctrl.h>
#include <windows.h>

#define SC_GUI_TOOLTIP_MAX_WIDTH_DIP 420

bool
sc_gui_tooltip_init(struct sc_gui_tooltip *tooltip, HWND owner, UINT dpi) {
    tooltip->window = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
                                      WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                      CW_USEDEFAULT, CW_USEDEFAULT,
                                      CW_USEDEFAULT, CW_USEDEFAULT,
                                      owner, NULL, GetModuleHandleW(NULL), NULL);
    if (!tooltip->window) {
        return false;
    }

    sc_gui_tooltip_set_dpi(tooltip, dpi);
    SendMessageW(tooltip->window, TTM_SETDELAYTIME, TTDT_INITIAL,
                 MAKELPARAM(450, 0));
    return true;
}

void
sc_gui_tooltip_set_dpi(struct sc_gui_tooltip *tooltip, UINT dpi) {
    if (!tooltip->window) {
        return;
    }
    int max_width = MulDiv(SC_GUI_TOOLTIP_MAX_WIDTH_DIP, (int) dpi, 96);
    SendMessageW(tooltip->window, TTM_SETMAXTIPWIDTH, 0, max_width);
}

bool
sc_gui_tooltip_attach(struct sc_gui_tooltip *tooltip, HWND control,
                      const wchar_t *text) {
    if (!tooltip->window || !control || !text) {
        return false;
    }

    TOOLINFOW info = {
        .cbSize = sizeof(info),
        .uFlags = TTF_IDISHWND | TTF_SUBCLASS,
        .hwnd = GetParent(control),
        .uId = (UINT_PTR) control,
        .lpszText = (LPWSTR) text,
    };
    return SendMessageW(tooltip->window, TTM_ADDTOOLW, 0, (LPARAM) &info)
        != FALSE;
}

void
sc_gui_tooltip_destroy(struct sc_gui_tooltip *tooltip) {
    if (tooltip->window) {
        DestroyWindow(tooltip->window);
        tooltip->window = NULL;
    }
}
