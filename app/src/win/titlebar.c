#include "titlebar.h"

#include <stddef.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <SDL3/SDL_properties.h>

#include "input_manager.h"
#include "screen.h"
#include "win/win32_util.h"

#define SC_TITLEBAR_PROP L"scrcpy.titlebar"
#define SC_TITLEBAR_TIMER_ID 0x5C01
#define SC_TITLEBAR_TOOLTIP_DELAY_MS 450
#define SC_TITLEBAR_ACTION_MAX 4

static const wchar_t SC_TITLEBAR_TOOLTIP_FULLSCREEN[] =
    L"进入全屏。默认快捷键：F11 或左 Alt + F；全屏时按 Esc 返回。";

struct titlebar_action {
    enum sc_input_manager_action action; // action dispatched on click
    const wchar_t *label; // concise button label
    const wchar_t *tooltip; // descriptive hover text
};

/**
 * Build the ordered actions for a display or camera video window.
 *
 * @param titlebar Title-bar state owning the input manager.
 * @param actions Destination action array.
 * @return Number of populated actions.
 */
static size_t
build_actions(struct sc_screen_titlebar *titlebar,
              struct titlebar_action actions[SC_TITLEBAR_ACTION_MAX]) {
    const struct sc_input_manager *im = &titlebar->screen->im;
    if (titlebar->screen->camera) {
        actions[0] = (struct titlebar_action) {
            .action = SC_INPUT_MANAGER_ACTION_CAMERA_ZOOM_OUT,
            .label = L"缩小",
            .tooltip = L"缩小相机画面。默认快捷键：左 Alt + ↓。",
        };
        actions[1] = (struct titlebar_action) {
            .action = SC_INPUT_MANAGER_ACTION_CAMERA_TOGGLE_TORCH,
            .label = im->camera_torch_on ? L"关灯" : L"开灯",
            .tooltip = im->camera_torch_on
                ? L"关闭相机闪光灯。默认快捷键：左 Alt + T。"
                : L"开启相机闪光灯。默认快捷键：左 Alt + T。",
        };
        actions[2] = (struct titlebar_action) {
            .action = SC_INPUT_MANAGER_ACTION_CAMERA_ZOOM_IN,
            .label = L"放大",
            .tooltip = L"放大相机画面。默认快捷键：左 Alt + ↑。",
        };
        actions[3] = (struct titlebar_action) {
            .action = SC_INPUT_MANAGER_ACTION_TOGGLE_FULLSCREEN,
            .label = L"全屏",
            .tooltip = SC_TITLEBAR_TOOLTIP_FULLSCREEN,
        };
        return 4;
    }

    actions[0] = (struct titlebar_action) {
        .action = SC_INPUT_MANAGER_ACTION_ROTATE_DEVICE,
        .label = L"旋转",
        .tooltip = L"旋转设备屏幕。默认快捷键：左 Alt + R。",
    };
    actions[1] = (struct titlebar_action) {
        .action = SC_INPUT_MANAGER_ACTION_EXPAND_NOTIFICATION,
        .label = L"通知",
        .tooltip = L"展开安卓通知栏。默认快捷键：左 Alt + N。",
    };
    actions[2] = (struct titlebar_action) {
        .action = SC_INPUT_MANAGER_ACTION_TOGGLE_FULLSCREEN,
        .label = L"全屏",
        .tooltip = SC_TITLEBAR_TOOLTIP_FULLSCREEN,
    };
    return 3;
}

/**
 * Refresh the title-bar font for the current window DPI.
 *
 * @param titlebar Title-bar state receiving the font.
 * @return true when a font was created.
 */
static bool
update_font(struct sc_screen_titlebar *titlebar) {
    UINT dpi = sc_win32_get_dpi(titlebar->window);
    int height = -MulDiv(9, (int) dpi, 72);
    HFONT font = CreateFontW(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    if (!font) {
        return false;
    }
    if (titlebar->font) {
        DeleteObject(titlebar->font);
    }
    titlebar->font = font;
    return true;
}

/**
 * Compute screen-coordinate rectangles for visible title-bar actions.
 *
 * @param titlebar Title-bar state being laid out.
 * @param rects Destination rectangles in screen coordinates.
 * @return Number of visible actions after narrow-window folding.
 */
static size_t
get_action_rects(struct sc_screen_titlebar *titlebar,
                 RECT rects[SC_TITLEBAR_ACTION_MAX]) {
    if (!(GetWindowLongPtrW(titlebar->window, GWL_STYLE) & WS_CAPTION)) {
        return 0;
    }

    struct titlebar_action actions[SC_TITLEBAR_ACTION_MAX];
    size_t count = build_actions(titlebar, actions);

    RECT window;
    GetWindowRect(titlebar->window, &window);
    UINT dpi = sc_win32_get_dpi(titlebar->window);
    int frame_x = sc_win32_get_metric_for_dpi(SM_CXSIZEFRAME, dpi)
                + sc_win32_get_metric_for_dpi(SM_CXPADDEDBORDER, dpi);
    int frame_y = sc_win32_get_metric_for_dpi(SM_CYSIZEFRAME, dpi)
                + sc_win32_get_metric_for_dpi(SM_CXPADDEDBORDER, dpi);
    int system_button_width = sc_win32_get_metric_for_dpi(SM_CXSIZE, dpi);
    int minimum_system_width = sc_win32_scale(46, dpi);
    if (system_button_width < minimum_system_width) {
        system_button_width = minimum_system_width;
    }
    int button_width = sc_win32_scale(42, dpi);
    int right = window.right - frame_x - system_button_width * 3;
    int title_reserve = sc_win32_scale(88, dpi);
    while (count > 2
            && right - window.left - title_reserve
               < (int) count * button_width) {
        memmove(actions, actions + 1,
                (count - 1) * sizeof(actions[0]));
        --count;
    }
    if (right - window.left - title_reserve < (int) count * button_width) {
        return 0;
    }

    int left = right - (int) count * button_width;
    int top = window.top + frame_y;
    int height = sc_win32_get_metric_for_dpi(SM_CYCAPTION, dpi);
    for (size_t i = 0; i < count; ++i) {
        rects[i] = (RECT) {
            .left = left + (int) i * button_width,
            .top = top,
            .right = left + (int) (i + 1) * button_width,
            .bottom = top + height,
        };
    }
    return count;
}

/**
 * Return the visible action index at a screen-coordinate point.
 *
 * @param titlebar Title-bar state being queried.
 * @param point Screen-coordinate point.
 * @return Visible action index, or -1 when no action contains the point.
 */
static int
find_action_at_point(struct sc_screen_titlebar *titlebar, POINT point) {
    RECT rects[SC_TITLEBAR_ACTION_MAX];
    size_t count = get_action_rects(titlebar, rects);
    for (size_t i = 0; i < count; ++i) {
        if (PtInRect(&rects[i], point)) {
            return (int) i;
        }
    }
    return -1;
}

/**
 * Request a non-client repaint without changing window geometry.
 *
 * @param titlebar Title-bar state to repaint.
 */
static void
invalidate_titlebar(struct sc_screen_titlebar *titlebar) {
    RedrawWindow(titlebar->window, NULL, NULL,
                 RDW_FRAME | RDW_INVALIDATE | RDW_NOERASE);
}

/**
 * Deactivate and clear the manual tooltip.
 *
 * @param titlebar Title-bar state owning the tooltip.
 */
static void
hide_tooltip(struct sc_screen_titlebar *titlebar) {
    if (titlebar->tooltip) {
        SendMessageW(titlebar->tooltip, TTM_TRACKACTIVATE, FALSE,
                     (LPARAM) &titlebar->tool_info);
    }
}

/**
 * Paint custom actions over the DWM title bar.
 *
 * @param titlebar Title-bar state to paint.
 */
static void
paint_actions(struct sc_screen_titlebar *titlebar) {
    RECT rects[SC_TITLEBAR_ACTION_MAX];
    size_t count = get_action_rects(titlebar, rects);
    if (!count) {
        return;
    }

    struct titlebar_action actions[SC_TITLEBAR_ACTION_MAX];
    size_t action_count = build_actions(titlebar, actions);
    if (action_count > count) {
        memmove(actions, actions + (action_count - count),
                count * sizeof(actions[0]));
    }

    RECT window;
    GetWindowRect(titlebar->window, &window);
    HDC dc = GetWindowDC(titlebar->window);
    if (!dc) {
        return;
    }

    int saved = SaveDC(dc);
    if (saved) {
        SetBkMode(dc, TRANSPARENT);
        HFONT old_font = SelectObject(
            dc, titlebar->font ? titlebar->font
                               : GetStockObject(DEFAULT_GUI_FONT));

        for (size_t i = 0; i < count; ++i) {
            RECT rect = rects[i];
            OffsetRect(&rect, -window.left, -window.top);

            bool hover = titlebar->hover == (int) i;
            bool pressed = titlebar->pressed == (int) i;
            bool enabled = sc_input_manager_action_available(
                &titlebar->screen->im, actions[i].action);
            bool active = actions[i].action
                       == SC_INPUT_MANAGER_ACTION_CAMERA_TOGGLE_TORCH
                       && titlebar->screen->im.camera_torch_on;

            if (pressed || hover) {
                HBRUSH brush = CreateSolidBrush(
                    GetSysColor(COLOR_HIGHLIGHT));
                FillRect(dc, &rect, brush);
                DeleteObject(brush);
            }

            if (active) {
                RECT indicator = rect;
                indicator.top = indicator.bottom - 2;
                HBRUSH brush = CreateSolidBrush(GetSysColor(COLOR_HOTLIGHT));
                FillRect(dc, &indicator, brush);
                DeleteObject(brush);
            }

            SetTextColor(dc, !enabled ? GetSysColor(COLOR_GRAYTEXT)
                            : hover || pressed
                                ? GetSysColor(COLOR_HIGHLIGHTTEXT)
                                : GetSysColor(COLOR_CAPTIONTEXT));
            DrawTextW(dc, actions[i].label, -1, &rect,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }

        SelectObject(dc, old_font);
        RestoreDC(dc, saved);
    }
    ReleaseDC(titlebar->window, dc);
}

/**
 * Show the tooltip for the currently hovered action.
 *
 * @param titlebar Title-bar state owning the hover index.
 */
static void
show_tooltip(struct sc_screen_titlebar *titlebar) {
    RECT rects[SC_TITLEBAR_ACTION_MAX];
    size_t count = get_action_rects(titlebar, rects);
    if (titlebar->hover < 0 || (size_t) titlebar->hover >= count) {
        return;
    }

    struct titlebar_action actions[SC_TITLEBAR_ACTION_MAX];
    size_t total = build_actions(titlebar, actions);
    size_t action_index = total - count + (size_t) titlebar->hover;
    const wchar_t *text = actions[action_index].tooltip;
    wcsncpy(titlebar->tooltip_text, text,
            sizeof(titlebar->tooltip_text) / sizeof(titlebar->tooltip_text[0])
            - 1);
    titlebar->tooltip_text[
        sizeof(titlebar->tooltip_text) / sizeof(titlebar->tooltip_text[0]) - 1]
        = L'\0';

    titlebar->tool_info.lpszText = titlebar->tooltip_text;
    SendMessageW(titlebar->tooltip, TTM_UPDATETIPTEXTW, 0,
                 (LPARAM) &titlebar->tool_info);
    POINT point;
    GetCursorPos(&point);
    SendMessageW(titlebar->tooltip, TTM_TRACKPOSITION, 0,
                 MAKELPARAM(point.x + 12, point.y + 18));
    SendMessageW(titlebar->tooltip, TTM_TRACKACTIVATE, TRUE,
                 (LPARAM) &titlebar->tool_info);
}

/**
 * Update hover state and tooltip scheduling from the current cursor.
 *
 * @param titlebar Title-bar state to update.
 */
static void
update_hover(struct sc_screen_titlebar *titlebar) {
    POINT point;
    GetCursorPos(&point);
    int hover = find_action_at_point(titlebar, point);

    if (hover != titlebar->hover) {
        titlebar->hover = hover;
        KillTimer(titlebar->window, SC_TITLEBAR_TIMER_ID);
        hide_tooltip(titlebar);
        if (hover >= 0) {
            SetTimer(titlebar->window, SC_TITLEBAR_TIMER_ID,
                     SC_TITLEBAR_TOOLTIP_DELAY_MS, NULL);
        }
        invalidate_titlebar(titlebar);
    }

    if (!titlebar->tracking_leave) {
        TRACKMOUSEEVENT track = {
            .cbSize = sizeof(track),
            .dwFlags = TME_NONCLIENT | TME_LEAVE,
            .hwndTrack = titlebar->window,
        };
        titlebar->tracking_leave = TrackMouseEvent(&track);
    }
}

/**
 * Dispatch the action represented by one visible title-bar button.
 *
 * @param titlebar Title-bar state receiving the command.
 * @param index Visible action index.
 */
static void
activate_action(struct sc_screen_titlebar *titlebar, int index) {
    RECT rects[SC_TITLEBAR_ACTION_MAX];
    size_t count = get_action_rects(titlebar, rects);
    if (index < 0 || (size_t) index >= count) {
        return;
    }

    struct titlebar_action actions[SC_TITLEBAR_ACTION_MAX];
    size_t total = build_actions(titlebar, actions);
    size_t action_index = total - count + (size_t) index;
    sc_input_manager_do_action(&titlebar->screen->im,
                               actions[action_index].action);
    invalidate_titlebar(titlebar);
}

/**
 * Begin a title-bar action press when the mouse targets an action.
 *
 * @param titlebar Title-bar state receiving the press.
 * @param point Screen-coordinate mouse position.
 * @return true when the click belongs to an action button.
 */
static bool
begin_action_click(struct sc_screen_titlebar *titlebar, POINT point) {
    int index = find_action_at_point(titlebar, point);
    if (index < 0) {
        return false;
    }

    RECT rects[SC_TITLEBAR_ACTION_MAX];
    size_t count = get_action_rects(titlebar, rects);
    struct titlebar_action actions[SC_TITLEBAR_ACTION_MAX];
    size_t total = build_actions(titlebar, actions);
    size_t action_index = total - count + (size_t) index;
    if (!sc_input_manager_action_available(&titlebar->screen->im,
                                           actions[action_index].action)) {
        return true;
    }

    titlebar->pressed = index;
    SetCapture(titlebar->window);
    hide_tooltip(titlebar);
    KillTimer(titlebar->window, SC_TITLEBAR_TIMER_ID);
    invalidate_titlebar(titlebar);
    return true;
}

/**
 * Finish an action press and activate it only when released on the button.
 *
 * @param titlebar Title-bar state receiving the release.
 */
static void
finish_action_click(struct sc_screen_titlebar *titlebar) {
    int index = titlebar->pressed;
    if (index < 0) {
        return;
    }

    POINT point;
    GetCursorPos(&point);
    bool activate = find_action_at_point(titlebar, point) == index;
    titlebar->pressed = -1;
    ReleaseCapture();
    if (activate) {
        activate_action(titlebar, index);
    }
    invalidate_titlebar(titlebar);
}

/**
 * Subclassed Win32 window procedure for one SDL video window.
 *
 * @param window Native window receiving the message.
 * @param message Windows message identifier.
 * @param wparam Message-specific first parameter.
 * @param lparam Message-specific second parameter.
 * @return Message-specific result.
 */
static LRESULT CALLBACK
titlebar_window_proc(HWND window, UINT message, WPARAM wparam,
                     LPARAM lparam) {
    struct sc_screen_titlebar *titlebar =
        (struct sc_screen_titlebar *) GetPropW(window, SC_TITLEBAR_PROP);
    if (!titlebar) {
        return DefWindowProcW(window, message, wparam, lparam);
    }

    switch (message) {
        case WM_NCHITTEST: {
            LRESULT hit = CallWindowProcW(titlebar->old_proc, window, message,
                                          wparam, lparam);
            if (hit != HTCAPTION) {
                return hit;
            }
            POINT point = {
                .x = GET_X_LPARAM(lparam),
                .y = GET_Y_LPARAM(lparam),
            };
            return find_action_at_point(titlebar, point) >= 0
                ? HTMENU : hit;
        }
        case WM_NCPAINT: {
            LRESULT result = CallWindowProcW(titlebar->old_proc, window,
                                             message, wparam, lparam);
            paint_actions(titlebar);
            return result;
        }
        case WM_NCMOUSEMOVE: {
            update_hover(titlebar);
            return CallWindowProcW(titlebar->old_proc, window, message,
                                   wparam, lparam);
        }
        case WM_NCMOUSELEAVE: {
            titlebar->tracking_leave = false;
            titlebar->hover = -1;
            titlebar->pressed = -1;
            KillTimer(window, SC_TITLEBAR_TIMER_ID);
            hide_tooltip(titlebar);
            invalidate_titlebar(titlebar);
            return CallWindowProcW(titlebar->old_proc, window, message,
                                   wparam, lparam);
        }
        case WM_TIMER:
            if (wparam == SC_TITLEBAR_TIMER_ID) {
                show_tooltip(titlebar);
                return 0;
            }
            break;
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONDBLCLK:
            if (wparam == HTMENU) {
                POINT point = {
                    .x = GET_X_LPARAM(lparam),
                    .y = GET_Y_LPARAM(lparam),
                };
                if (begin_action_click(titlebar, point)) {
                    return 0;
                }
            }
            break;
        case WM_NCLBUTTONUP:
            if (titlebar->pressed >= 0) {
                finish_action_click(titlebar);
                return 0;
            }
            break;
        case WM_MOUSEMOVE:
            break;
        case WM_LBUTTONUP:
            if (titlebar->pressed >= 0) {
                finish_action_click(titlebar);
                return 0;
            }
            break;
        case WM_CAPTURECHANGED:
            if (titlebar->pressed >= 0) {
                titlebar->pressed = -1;
                invalidate_titlebar(titlebar);
            }
            break;
        case WM_DPICHANGED: {
            LRESULT result = CallWindowProcW(titlebar->old_proc, window,
                                             message, wparam, lparam);
            update_font(titlebar);
            invalidate_titlebar(titlebar);
            return result;
        }
        case WM_NCACTIVATE:
        case WM_STYLECHANGED:
        case WM_THEMECHANGED:
        case WM_SETTINGCHANGE: {
            LRESULT result = CallWindowProcW(titlebar->old_proc, window,
                                             message, wparam, lparam);
            invalidate_titlebar(titlebar);
            return result;
        }
        case WM_SIZE:
        case WM_MOVE: {
            titlebar->hover = -1;
            titlebar->pressed = -1;
            KillTimer(window, SC_TITLEBAR_TIMER_ID);
            hide_tooltip(titlebar);
            LRESULT result = CallWindowProcW(titlebar->old_proc, window,
                                             message, wparam, lparam);
            invalidate_titlebar(titlebar);
            return result;
        }
        case WM_NCDESTROY:
            RemovePropW(window, SC_TITLEBAR_PROP);
            break;
    }
    return CallWindowProcW(titlebar->old_proc, window, message, wparam, lparam);
}

bool
sc_screen_titlebar_init(struct sc_screen_titlebar *titlebar,
                        struct sc_screen *screen, SDL_Window *window) {
    memset(titlebar, 0, sizeof(*titlebar));
    titlebar->hover = -1;
    titlebar->pressed = -1;
    titlebar->screen = screen;

    INITCOMMONCONTROLSEX controls = {
        .dwSize = sizeof(controls),
        .dwICC = ICC_WIN95_CLASSES,
    };
    InitCommonControlsEx(&controls);

    titlebar->tooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL,
                                        WS_POPUP | TTS_ALWAYSTIP
                                        | TTS_NOPREFIX,
                                        CW_USEDEFAULT, CW_USEDEFAULT,
                                        CW_USEDEFAULT, CW_USEDEFAULT,
                                        NULL, NULL, GetModuleHandleW(NULL),
                                        NULL);
    if (!titlebar->tooltip) {
        return false;
    }
    SendMessageW(titlebar->tooltip, TTM_SETMAXTIPWIDTH, 0, 400);

    SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    titlebar->window = (HWND) SDL_GetPointerProperty(
        properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    if (!titlebar->window) {
        DestroyWindow(titlebar->tooltip);
        titlebar->tooltip = NULL;
        return false;
    }

    if (!update_font(titlebar)) {
        DestroyWindow(titlebar->tooltip);
        titlebar->tooltip = NULL;
        return false;
    }

    titlebar->tool_info.cbSize = sizeof(titlebar->tool_info);
    titlebar->tool_info.uFlags = TTF_TRACK;
    titlebar->tool_info.hwnd = titlebar->window;
    titlebar->tool_info.uId = 1;
    titlebar->tool_info.lpszText = (LPWSTR) L"";
    if (!SendMessageW(titlebar->tooltip, TTM_ADDTOOLW, 0,
                      (LPARAM) &titlebar->tool_info)) {
        DestroyWindow(titlebar->tooltip);
        titlebar->tooltip = NULL;
        DeleteObject(titlebar->font);
        titlebar->font = NULL;
        return false;
    }

    if (!SetPropW(titlebar->window, SC_TITLEBAR_PROP, titlebar)) {
        DestroyWindow(titlebar->tooltip);
        titlebar->tooltip = NULL;
        DeleteObject(titlebar->font);
        titlebar->font = NULL;
        return false;
    }

    SetLastError(ERROR_SUCCESS);
    LONG_PTR old_proc = SetWindowLongPtrW(
        titlebar->window, GWLP_WNDPROC, (LONG_PTR) titlebar_window_proc);
    if (!old_proc && GetLastError() != ERROR_SUCCESS) {
        RemovePropW(titlebar->window, SC_TITLEBAR_PROP);
        DestroyWindow(titlebar->tooltip);
        titlebar->tooltip = NULL;
        DeleteObject(titlebar->font);
        titlebar->font = NULL;
        return false;
    }
    titlebar->old_proc = (WNDPROC) old_proc;

    titlebar->active = true;
    invalidate_titlebar(titlebar);
    return true;
}

void
sc_screen_titlebar_destroy(struct sc_screen_titlebar *titlebar) {
    if (!titlebar->active) {
        return;
    }
    if (titlebar->window) {
        KillTimer(titlebar->window, SC_TITLEBAR_TIMER_ID);
    }
    hide_tooltip(titlebar);
    if (titlebar->tooltip) {
        DestroyWindow(titlebar->tooltip);
        titlebar->tooltip = NULL;
    }
    if (titlebar->font) {
        DeleteObject(titlebar->font);
        titlebar->font = NULL;
    }
    if (titlebar->window && IsWindow(titlebar->window)) {
        if (titlebar->old_proc) {
            SetWindowLongPtrW(titlebar->window, GWLP_WNDPROC,
                              (LONG_PTR) titlebar->old_proc);
        }
        RemovePropW(titlebar->window, SC_TITLEBAR_PROP);
    }
    titlebar->window = NULL;
    titlebar->old_proc = NULL;
    titlebar->hover = -1;
    titlebar->pressed = -1;
    titlebar->active = false;
}
