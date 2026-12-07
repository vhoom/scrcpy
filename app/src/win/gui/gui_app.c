#include "gui_app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <commctrl.h>

#include "gui_command.h"
#include "gui_device.h"
#include "gui_file_log.h"
#include "gui_process.h"
#include "gui_text.h"
#include "gui_tooltip.h"
#include "util/str.h"
#include "win/win32_util.h"

#define SC_GUI_CLASS_NAME L"ScrcpyCompactGui"
#define SC_GUI_WINDOW_TITLE L"scrcpy"

enum control_id {
    SC_GUI_ID_DEVICE = 100,
    SC_GUI_ID_REFRESH,
    SC_GUI_ID_SOURCE,
    SC_GUI_ID_CAMERA_ID,
    SC_GUI_ID_AUDIO,
    SC_GUI_ID_CONTROL,
    SC_GUI_ID_FULLSCREEN,
    SC_GUI_ID_ALWAYS_ON_TOP,
    SC_GUI_ID_START,
    SC_GUI_ID_STOP,
};

struct sc_gui_app {
    HWND window; // GUI main window
    HFONT font; // DPI-scaled UI font
    HFONT mono_font; // log editor font

    HWND device_label;
    HWND device_combo;
    HWND refresh_button;
    HWND source_label;
    HWND source_combo;
    HWND camera_label;
    HWND camera_edit;
    HWND audio_check;
    HWND control_check;
    HWND fullscreen_check;
    HWND always_on_top_check;
    HWND log_label;
    HWND log_edit;
    HWND status_label;
    HWND start_button;
    HWND stop_button;

    struct sc_gui_device_list devices; // current adb discovery result
    struct sc_gui_process process; // active scrcpy child
    struct sc_gui_file_log file_log; // disk copy of displayed log lines
    struct sc_gui_tooltip tooltip; // native descriptions for visible controls
};

/**
 * Replace an application font.
 *
 * @param slot Font slot to update.
 * @param font Newly created font.
 */
static void
replace_font(HFONT *slot, HFONT font) {
    if (*slot) {
        DeleteObject(*slot);
    }
    *slot = font;
}

/**
 * Create DPI-scaled interface fonts.
 *
 * @param app Application whose font slots are updated.
 * @param dpi Window DPI.
 */
static void
update_fonts(struct sc_gui_app *app, UINT dpi) {
    int ui_height = -MulDiv(9, (int) dpi, 72);
    int mono_height = -MulDiv(10, (int) dpi, 72);
    replace_font(&app->font, CreateFontW(ui_height, 0, 0, 0, FW_NORMAL,
                                         FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                         CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY,
                                         DEFAULT_PITCH | FF_DONTCARE,
                                         L"Segoe UI"));
    replace_font(&app->mono_font, CreateFontW(mono_height, 0, 0, 0, FW_NORMAL,
                                              FALSE, FALSE, FALSE,
                                              DEFAULT_CHARSET,
                                              OUT_DEFAULT_PRECIS,
                                              CLIP_DEFAULT_PRECIS,
                                              CLEARTYPE_QUALITY,
                                              FIXED_PITCH | FF_MODERN,
                                              L"Consolas"));
}

/**
 * Apply the current application fonts to every child control.
 *
 * @param app Application owning the controls and fonts.
 */
static void
apply_fonts(struct sc_gui_app *app) {
    HWND controls[] = {
        app->device_label, app->device_combo, app->refresh_button,
        app->source_label, app->source_combo, app->camera_label,
        app->camera_edit, app->audio_check, app->control_check,
        app->fullscreen_check, app->always_on_top_check,
        app->log_label, app->status_label, app->start_button,
        app->stop_button,
    };
    for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i) {
        SendMessageW(controls[i], WM_SETFONT, (WPARAM) app->font, TRUE);
    }
    SendMessageW(app->log_edit, WM_SETFONT, (WPARAM) app->mono_font, TRUE);
}

/**
 * Create a child control with standard font and positioning state.
 *
 * @param app Application owning the new control.
 * @param class_name Win32 window class name.
 * @param text Initial control text.
 * @param style Control style.
 * @param ex_style Extended window style.
 * @param id Numeric control identifier.
 * @return Created control handle, or NULL on failure.
 */
static HWND
create_control(struct sc_gui_app *app, const wchar_t *class_name,
               const wchar_t *text, DWORD style, DWORD ex_style, int id) {
    return CreateWindowExW(ex_style, class_name, text, WS_CHILD | WS_VISIBLE
                           | style, 0, 0, 0, 0, app->window,
                           (HMENU)(INT_PTR) id, GetModuleHandleW(NULL), NULL);
}

/**
 * Attach concise descriptions to every user-configurable control.
 *
 * @param app Application whose controls receive tooltips.
 * @return true when the tooltip window and all tools were created.
 */
static bool
create_control_tooltips(struct sc_gui_app *app) {
    if (!sc_gui_tooltip_init(&app->tooltip, app->window,
                            sc_win32_get_dpi(app->window))) {
        return false;
    }

    const struct {
        HWND control; // control receiving the description
        const wchar_t *text; // persistent native tooltip text
    } entries[] = {
        { app->device_combo,
          L"选择要连接的设备；只连接一台设备时可保留“自动选择”。" },
        { app->refresh_button,
          L"重新扫描 USB 和无线 ADB 设备。当前会话不会因此重启。" },
        { app->source_combo,
          L"选择“投影屏幕”或“相机”。运行中修改后，点击“应用并重启”切换模式。" },
        { app->camera_edit,
          L"输入相机模式的设备 ID；留空时由 scrcpy 自动选择。" },
        { app->audio_check,
          L"播放安卓设备音频，需要 Android 11 或更高版本。" },
        { app->control_check,
          L"允许用鼠标和键盘控制设备；关闭后只能观看画面。" },
        { app->fullscreen_check,
          L"启动后直接进入全屏；全屏时按 Esc 或 F11 返回窗口。" },
        { app->always_on_top_check,
          L"让视频窗口保持在其他窗口上层，便于持续查看。" },
        { app->log_edit,
          L"显示设备扫描、启动命令和运行输出，并同步写入 .log 文件。" },
        { app->start_button,
          L"使用当前设置启动会话；运行中点击会先停止旧会话再按新设置启动。" },
        { app->stop_button,
          L"结束当前屏幕投影或相机会话，并恢复主界面操作。" },
    };

    for (size_t i = 0; i < ARRAY_LEN(entries); ++i) {
        if (!sc_gui_tooltip_attach(&app->tooltip, entries[i].control,
                                   entries[i].text)) {
            sc_gui_tooltip_destroy(&app->tooltip);
            return false;
        }
    }
    return true;
}

/**
 * Create all main-window child controls.
 *
 * @param app Application receiving the controls.
 * @return true when every required control was created.
 */
static bool
create_controls(struct sc_gui_app *app) {
    app->device_label = create_control(app, L"STATIC", L"设备",
                                       SS_LEFT, 0, 0);
    app->device_combo = create_control(app, L"COMBOBOX", L"",
                                       CBS_DROPDOWN | WS_VSCROLL
                                       | WS_TABSTOP, WS_EX_CLIENTEDGE,
                                       SC_GUI_ID_DEVICE);
    app->refresh_button = create_control(app, L"BUTTON", L"刷新",
                                         BS_PUSHBUTTON | WS_TABSTOP, 0,
                                         SC_GUI_ID_REFRESH);
    app->source_label = create_control(app, L"STATIC", L"模式",
                                       SS_LEFT, 0, 0);
    app->source_combo = create_control(app, L"COMBOBOX", L"",
                                       CBS_DROPDOWNLIST | WS_VSCROLL
                                       | WS_TABSTOP, WS_EX_CLIENTEDGE,
                                       SC_GUI_ID_SOURCE);
    app->camera_label = create_control(app, L"STATIC", L"相机 ID",
                                       SS_LEFT, 0, 0);
    app->camera_edit = create_control(app, L"EDIT", L"",
                                      ES_AUTOHSCROLL | WS_TABSTOP,
                                      WS_EX_CLIENTEDGE, SC_GUI_ID_CAMERA_ID);
    app->audio_check = create_control(app, L"BUTTON", L"播放音频",
                                      BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                                      SC_GUI_ID_AUDIO);
    app->control_check = create_control(app, L"BUTTON", L"启用控制",
                                        BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                                        SC_GUI_ID_CONTROL);
    app->fullscreen_check = create_control(app, L"BUTTON", L"全屏启动",
                                           BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                                           SC_GUI_ID_FULLSCREEN);
    app->always_on_top_check =
        create_control(app, L"BUTTON", L"始终置顶",
                       BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                       SC_GUI_ID_ALWAYS_ON_TOP);
    app->log_label = create_control(app, L"STATIC", L"运行日志",
                                    SS_LEFT, 0, 0);
    app->log_edit = create_control(app, L"EDIT", L"",
                                   ES_MULTILINE | ES_AUTOVSCROLL
                                   | ES_READONLY | WS_VSCROLL | WS_TABSTOP,
                                   WS_EX_CLIENTEDGE, 0);
    app->status_label = create_control(app, L"STATIC",
                                       L"就绪。选择设备与模式后启动；运行中可修改设置并重启会话。",
                                       SS_LEFT | SS_PATHELLIPSIS, 0, 0);
    app->start_button = create_control(app, L"BUTTON", L"启动",
                                       BS_DEFPUSHBUTTON | WS_TABSTOP, 0,
                                       SC_GUI_ID_START);
    app->stop_button = create_control(app, L"BUTTON", L"停止",
                                      BS_PUSHBUTTON | WS_TABSTOP, 0,
                                      SC_GUI_ID_STOP);

    SendMessageW(app->source_combo, CB_ADDSTRING, 0,
                 (LPARAM) L"投影屏幕");
    SendMessageW(app->source_combo, CB_ADDSTRING, 0,
                 (LPARAM) L"相机");
    SendMessageW(app->source_combo, CB_SETCURSEL, 0, 0);

    SendMessageW(app->audio_check, BM_SETCHECK, BST_CHECKED, 0);
    SendMessageW(app->control_check, BM_SETCHECK, BST_CHECKED, 0);
    EnableWindow(app->camera_edit, FALSE);
    EnableWindow(app->stop_button, FALSE);

    bool ok = app->device_label && app->device_combo && app->refresh_button
           && app->source_label && app->source_combo && app->camera_label
           && app->camera_edit && app->audio_check && app->control_check
           && app->fullscreen_check && app->always_on_top_check
           && app->log_label && app->log_edit && app->status_label
           && app->start_button && app->stop_button;
    if (!ok) {
        return false;
    }

    update_fonts(app, sc_win32_get_dpi(app->window));
    apply_fonts(app);
    if (!create_control_tooltips(app)) {
        // Tooltips are supplemental; the form remains usable without them.
        SetWindowTextW(app->status_label, L"界面可用，但功能提示不可用。");
    }
    return true;
}

/**
 * Position every child control for the current client size.
 *
 * @param app Application whose controls are arranged.
 */
static void
layout_controls(struct sc_gui_app *app) {
    RECT rect;
    GetClientRect(app->window, &rect);
    UINT dpi = sc_win32_get_dpi(app->window);
    int margin = sc_win32_scale(18, dpi);
    int gap = sc_win32_scale(10, dpi);
    int row_height = sc_win32_scale(28, dpi);
    int label_width = sc_win32_scale(58, dpi);
    int button_width = sc_win32_scale(82, dpi);
    int width = rect.right;
    int height = rect.bottom;

    HDWP deferred = BeginDeferWindowPos(16);
    int y = margin;
    deferred = DeferWindowPos(deferred, app->device_label, NULL, margin, y,
                              label_width, row_height, SWP_NOZORDER);
    deferred = DeferWindowPos(deferred, app->device_combo, NULL,
                              margin + label_width, y,
                              width - margin * 2 - label_width * 2 - gap * 2
                              - button_width,
                              sc_win32_scale(180, dpi), SWP_NOZORDER);
    deferred = DeferWindowPos(deferred, app->refresh_button, NULL,
                              width - margin - button_width, y,
                              button_width, row_height, SWP_NOZORDER);

    y += row_height + gap;
    deferred = DeferWindowPos(deferred, app->source_label, NULL, margin, y,
                              label_width, row_height, SWP_NOZORDER);
    int source_width = sc_win32_scale(148, dpi);
    // A drop-down combo needs room for its closed row and the popup list.
    int source_height = sc_win32_scale(180, dpi);
    deferred = DeferWindowPos(deferred, app->source_combo, NULL,
                              margin + label_width, y, source_width,
                              source_height, SWP_NOZORDER);
    int camera_label_x = margin + label_width + source_width + gap * 2;
    deferred = DeferWindowPos(deferred, app->camera_label, NULL,
                              camera_label_x, y, sc_win32_scale(58, dpi),
                              row_height, SWP_NOZORDER);
    int camera_edit_x = camera_label_x + sc_win32_scale(58, dpi);
    deferred = DeferWindowPos(deferred, app->camera_edit, NULL, camera_edit_x,
                              y, width - margin - camera_edit_x, row_height,
                              SWP_NOZORDER);

    y += row_height + gap;
    int check_width = sc_win32_scale(116, dpi);
    deferred = DeferWindowPos(deferred, app->audio_check, NULL, margin, y,
                              check_width, row_height, SWP_NOZORDER);
    deferred = DeferWindowPos(deferred, app->control_check, NULL,
                              margin + check_width, y, check_width,
                              row_height, SWP_NOZORDER);
    deferred = DeferWindowPos(deferred, app->fullscreen_check, NULL,
                              margin + check_width * 2, y, check_width,
                              row_height, SWP_NOZORDER);
    deferred = DeferWindowPos(deferred, app->always_on_top_check, NULL,
                              margin + check_width * 3, y, check_width,
                              row_height, SWP_NOZORDER);

    y += row_height + gap * 2;
    deferred = DeferWindowPos(deferred, app->log_label, NULL, margin, y,
                              width - margin * 2, sc_win32_scale(20, dpi),
                              SWP_NOZORDER);
    y += sc_win32_scale(24, dpi);
    int footer_height = sc_win32_scale(54, dpi);
    int log_height = height - y - footer_height - margin;
    if (log_height < sc_win32_scale(80, dpi)) {
        log_height = sc_win32_scale(80, dpi);
    }
    deferred = DeferWindowPos(deferred, app->log_edit, NULL, margin, y,
                              width - margin * 2, log_height, SWP_NOZORDER);

    int footer_y = height - margin - row_height;
    deferred = DeferWindowPos(deferred, app->status_label, NULL, margin,
                              footer_y, width - margin * 2 - button_width * 2
                              - gap * 2, row_height, SWP_NOZORDER);
    deferred = DeferWindowPos(deferred, app->stop_button, NULL,
                              width - margin - button_width * 2 - gap,
                              footer_y, button_width, row_height,
                              SWP_NOZORDER);
    deferred = DeferWindowPos(deferred, app->start_button, NULL,
                              width - margin - button_width, footer_y,
                              button_width, row_height, SWP_NOZORDER);
    EndDeferWindowPos(deferred);
}

/**
 * Append text to the read-only log editor.
 *
 * @param app Application containing the log editor.
 * @param text UTF-16 text to append.
 */
static void
append_log(struct sc_gui_app *app, const wchar_t *text) {
    sc_gui_file_log_write(&app->file_log, text);
    int len = GetWindowTextLengthW(app->log_edit);
    SendMessageW(app->log_edit, EM_SETSEL, (WPARAM) len, (LPARAM) len);
    SendMessageW(app->log_edit, EM_REPLACESEL, FALSE, (LPARAM) text);
    SendMessageW(app->log_edit, EM_REPLACESEL, FALSE, (LPARAM) L"\r\n");
}

/**
 * Append each non-empty line from UTF-8 text to the GUI log.
 *
 * @param app Application containing the log editor.
 * @param text UTF-8 text containing zero or more lines.
 */
static void
append_utf8_lines(struct sc_gui_app *app, const char *text) {
    wchar_t *wide = sc_gui_text_from_utf8(text);
    if (!wide) {
        return;
    }

    wchar_t *line = wide;
    while (line && *line) {
        wchar_t *next = wcschr(line, L'\n');
        if (next) {
            *next = L'\0';
        }
        size_t length = wcslen(line);
        if (length && line[length - 1] == L'\r') {
            line[length - 1] = L'\0';
        }
        if (*line) {
            append_log(app, line);
        }
        line = next ? next + 1 : NULL;
    }
    free(wide);
}

/**
 * Update the footer status text.
 *
 * @param app Application containing the status label.
 * @param text UTF-16 status text.
 */
static void
set_status(struct sc_gui_app *app, const wchar_t *text) {
    SetWindowTextW(app->status_label, text);
}

/**
 * Read UTF-8 text from an edit control.
 *
 * @param control Edit or combo control to read.
 * @return Newly allocated UTF-8 text, or NULL on failure.
 */
static char *
read_control_utf8(HWND control) {
    int len = GetWindowTextLengthW(control);
    wchar_t *text = malloc(((size_t) len + 1) * sizeof(*text));
    if (!text) {
        return NULL;
    }
    GetWindowTextW(control, text, len + 1);
    char *utf8 = sc_str_from_wchars(text);
    free(text);
    return utf8;
}

/**
 * Return true when the selected source is camera.
 *
 * @param app Application containing the source combo.
 * @return true for camera mode.
 */
static bool
is_camera_selected(const struct sc_gui_app *app) {
    return SendMessageW(app->source_combo, CB_GETCURSEL, 0, 0) == 1;
}

/**
 * Refresh adb devices and repopulate the device combo.
 *
 * @param app Application containing the device controls.
 */
static void
refresh_devices(struct sc_gui_app *app) {
    char error[256];
    HCURSOR previous = SetCursor(LoadCursorW(NULL, (LPCWSTR) IDC_WAIT));
    EnableWindow(app->refresh_button, FALSE);
    bool ok = sc_gui_device_list_refresh(&app->devices, error, sizeof(error));
    EnableWindow(app->refresh_button, TRUE);
    SetCursor(previous);

    append_log(app, L"> adb.exe devices -l");
    if (app->devices.diagnostic[0]) {
        append_utf8_lines(app, app->devices.diagnostic);
    } else {
        append_log(app, L"(no adb output)");
    }

    SendMessageW(app->device_combo, CB_RESETCONTENT, 0, 0);
    SendMessageW(app->device_combo, CB_ADDSTRING, 0,
                 (LPARAM) L"自动选择");

    size_t usable = 0;
    for (size_t i = 0; i < app->devices.count; ++i) {
        const struct sc_gui_device *device = &app->devices.devices[i];
        wchar_t *serial = sc_str_to_wchars(device->serial);
        wchar_t *state = sc_str_to_wchars(device->state);
        if (!serial || !state) {
            free(serial);
            free(state);
            continue;
        }

        size_t size = wcslen(serial) + wcslen(state) + 5;
        wchar_t *item = malloc(size * sizeof(*item));
        if (item) {
            _snwprintf(item, size, L"%ls  [%ls]", serial, state);
            LRESULT item_index = SendMessageW(
                app->device_combo, CB_ADDSTRING, 0, (LPARAM) item);
            if (item_index != CB_ERR) {
                SendMessageW(app->device_combo, CB_SETITEMDATA, item_index,
                             (LPARAM) i);
            }
            free(item);
        }
        if (!strcmp(device->state, "device")) {
            ++usable;
        }
        free(serial);
        free(state);
    }
    SendMessageW(app->device_combo, CB_SETCURSEL, 0, 0);

    if (ok) {
        wchar_t status[128];
        _snwprintf(status, sizeof(status) / sizeof(status[0]),
                   L"已发现 %zu 台设备，%zu 台可用。", app->devices.count,
                   usable);
        set_status(app, status);
        append_log(app, status);
    } else {
        wchar_t *message = sc_str_to_wchars(error);
        set_status(app, message ? message : L"设备刷新失败。");
        append_log(app, message ? message : L"设备刷新失败。");
        free(message);
    }

    if (!app->devices.count && ok) {
        append_log(app, L"未发现设备。可输入设备序号或先运行 adb connect。");
    }
}

/**
 * Return the selected device serial, excluding its status suffix.
 *
 * @param app Application containing the device combo.
 * @return Newly allocated UTF-8 serial, or an empty string for auto-selection.
 */
static char *
read_selected_serial(struct sc_gui_app *app) {
    int selected = (int) SendMessageW(app->device_combo, CB_GETCURSEL, 0, 0);
    if (selected == 0) {
        return strdup("");
    }
    if (selected == CB_ERR) {
        return NULL;
    }

    LRESULT item_data = SendMessageW(app->device_combo, CB_GETITEMDATA,
                                     selected, 0);
    if (item_data == CB_ERR || item_data < 0
            || (size_t) item_data >= app->devices.count) {
        return NULL;
    }
    return strdup(app->devices.devices[item_data].serial);
}

/**
 * Reflect the active session while keeping every setting editable.
 *
 * @param app Application whose action controls are updated.
 */
static void
update_session_controls(struct sc_gui_app *app) {
    bool running = app->process.running;
    EnableWindow(app->camera_edit, is_camera_selected(app));
    EnableWindow(app->stop_button, running);
    SetWindowTextW(app->start_button, running ? L"应用并重启" : L"启动");
}

/**
 * Build and start a scrcpy child process from current controls.
 *
 * @param app Application containing the configuration and controls.
 */
static void
start_session(struct sc_gui_app *app) {
    char *serial = read_selected_serial(app);
    char *camera_id = read_control_utf8(app->camera_edit);
    wchar_t executable_w[32768];
    DWORD executable_len = GetModuleFileNameW(NULL, executable_w,
                                              sizeof(executable_w)
                                              / sizeof(executable_w[0]));
    if (!serial || !camera_id || !executable_len
            || executable_len >= ARRAY_LEN(executable_w)) {
        free(serial);
        free(camera_id);
        set_status(app, L"无法读取启动参数。");
        return;
    }

    char *executable = sc_str_from_wchars(executable_w);
    if (!executable) {
        free(serial);
        free(camera_id);
        set_status(app, L"内存不足。");
        return;
    }

    struct sc_gui_command_config config = {
        .serial = serial,
        .camera = is_camera_selected(app),
        .camera_id = camera_id,
        .audio = SendMessageW(app->audio_check, BM_GETCHECK, 0, 0)
                 == BST_CHECKED,
        .control = SendMessageW(app->control_check, BM_GETCHECK, 0, 0)
                   == BST_CHECKED,
        .fullscreen = SendMessageW(app->fullscreen_check, BM_GETCHECK, 0, 0)
                      == BST_CHECKED,
        .always_on_top =
            SendMessageW(app->always_on_top_check, BM_GETCHECK, 0, 0)
            == BST_CHECKED,
    };
    char *command = sc_gui_command_build(executable, &config);
    free(serial);
    free(camera_id);
    free(executable);
    if (!command) {
        set_status(app, L"无法构建启动命令。");
        return;
    }

    wchar_t *command_w = sc_str_to_wchars(command);
    if (!command_w) {
        free(command);
        set_status(app, L"内存不足。");
        return;
    }

    size_t command_log_size = wcslen(command_w) + 3;
    wchar_t *command_log = malloc(command_log_size * sizeof(*command_log));
    if (command_log) {
        command_log[0] = L'>';
        command_log[1] = L' ';
        wcscpy(command_log + 2, command_w);
        append_log(app, command_log);
        free(command_log);
    }

    if (!sc_gui_process_start(&app->process, app->window, command_w)) {
        free(command_w);
        free(command);
        DWORD error = GetLastError();
        wchar_t status[160];
        _snwprintf(status, sizeof(status) / sizeof(status[0]),
                   L"启动失败（Windows 错误 %lu）。", error);
        set_status(app, status);
        append_log(app, status);
        return;
    }

    free(command_w);
    free(command);
    update_session_controls(app);
    set_status(app, L"正在运行。可修改设置后点击“应用并重启”，或点击“停止”结束会话。");
    append_log(app, L"scrcpy 子进程已启动。");
}

/**
 * Stop the active scrcpy child process.
 *
 * @param app Application owning the process.
 */
static void
stop_session(struct sc_gui_app *app) {
    if (!app->process.running) {
        return;
    }
    sc_gui_process_stop(&app->process);
    update_session_controls(app);
    set_status(app, L"会话已停止。");
    append_log(app, L"scrcpy 子进程已停止。");
}

/**
 * Handle main-window command notifications.
 *
 * @param app Application receiving the command.
 * @param id Control identifier.
 * @param notification Control notification code.
 */
static void
handle_command(struct sc_gui_app *app, int id, int notification) {
    if (notification != BN_CLICKED && notification != CBN_SELCHANGE) {
        return;
    }

    switch (id) {
        case SC_GUI_ID_REFRESH:
            refresh_devices(app);
            break;
        case SC_GUI_ID_SOURCE:
            EnableWindow(app->camera_edit, is_camera_selected(app));
            break;
        case SC_GUI_ID_START:
            if (app->process.running) {
                append_log(app, L"正在应用新设置并重启会话。");
                stop_session(app);
            }
            start_session(app);
            break;
        case SC_GUI_ID_STOP:
            stop_session(app);
            break;
        default:
            break;
    }
}

/**
 * Main window procedure for the GUI and its process notifications.
 *
 * @param window Window receiving the message.
 * @param message Windows message identifier.
 * @param wparam Message-specific first parameter.
 * @param lparam Message-specific second parameter.
 * @return Message-specific result.
 */
static LRESULT CALLBACK
window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    struct sc_gui_app *app =
        (struct sc_gui_app *) GetWindowLongPtrW(window, GWLP_USERDATA);

    if (message == WM_NCCREATE) {
        CREATESTRUCTW *create = (CREATESTRUCTW *) lparam;
        app = create->lpCreateParams;
        app->window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, (LONG_PTR) app);
    }

    switch (message) {
        case WM_CREATE:
            if (!create_controls(app)) {
                return -1;
            }
            layout_controls(app);
            refresh_devices(app);
            return 0;
        case WM_SIZE:
            if (app && wparam != SIZE_MINIMIZED) {
                layout_controls(app);
            }
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO *info = (MINMAXINFO *) lparam;
            UINT dpi = app ? sc_win32_get_dpi(window) : 96;
            info->ptMinTrackSize.x = sc_win32_scale(620, dpi);
            info->ptMinTrackSize.y = sc_win32_scale(470, dpi);
            return 0;
        }
        case WM_DPICHANGED: {
            if (!app) {
                break;
            }
            RECT *suggested = (RECT *) lparam;
            SetWindowPos(window, NULL, suggested->left, suggested->top,
                         suggested->right - suggested->left,
                         suggested->bottom - suggested->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            update_fonts(app, HIWORD(wparam));
            sc_gui_tooltip_set_dpi(&app->tooltip, HIWORD(wparam));
            apply_fonts(app);
            layout_controls(app);
            return 0;
        }
        case WM_COMMAND:
            if (app) {
                handle_command(app, LOWORD(wparam), HIWORD(wparam));
            }
            return 0;
        case SC_GUI_WM_LOG: {
            wchar_t *line = (wchar_t *) lparam;
            if (app) {
                append_log(app, line);
            }
            free(line);
            return 0;
        }
        case SC_GUI_WM_PROCESS_EXIT: {
            uint64_t session_id = (uint64_t) wparam;
            DWORD exit_code = (DWORD) lparam;
            if (!app || session_id != app->process.current_session_id) {
                return 0;
            }
            sc_gui_process_release(&app->process);
            update_session_controls(app);
            wchar_t status[96];
            _snwprintf(status, sizeof(status) / sizeof(status[0]),
                       L"会话已结束（退出码 %lu）。", exit_code);
            set_status(app, status);
            append_log(app, status);
            return 0;
        }
        case WM_CTLCOLORSTATIC:
            if ((HWND) lparam == app->status_label) {
                SetBkMode((HDC) wparam, TRANSPARENT);
            }
            break;
        case WM_CLOSE:
            append_log(app, L"GUI 正在退出。");
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            if (app) {
                stop_session(app);
                sc_gui_tooltip_destroy(&app->tooltip);
                DeleteObject(app->font);
                DeleteObject(app->mono_font);
                app->font = NULL;
                app->mono_font = NULL;
            }
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int
sc_gui_run(void) {
    INITCOMMONCONTROLSEX controls = {
        .dwSize = sizeof(controls),
        .dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES,
    };
    InitCommonControlsEx(&controls);

    WNDCLASSEXW window_class = {
        .cbSize = sizeof(window_class),
        .style = CS_HREDRAW | CS_VREDRAW,
        .lpfnWndProc = window_proc,
        .cbClsExtra = 0,
        .cbWndExtra = 0,
        .hInstance = GetModuleHandleW(NULL),
        .hIcon = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(0)),
        .hCursor = LoadCursorW(NULL, (LPCWSTR) IDC_ARROW),
        .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1),
        .lpszMenuName = NULL,
        .lpszClassName = SC_GUI_CLASS_NAME,
        .hIconSm = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(0)),
    };
    if (!RegisterClassExW(&window_class)) {
        return 1;
    }

    struct sc_gui_app app = {0};
    sc_gui_process_init(&app.process);
    bool file_log_ok = sc_gui_file_log_init(&app.file_log);

    HWND window = CreateWindowExW(WS_EX_APPWINDOW, SC_GUI_CLASS_NAME,
                                  SC_GUI_WINDOW_TITLE,
                                  WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                  CW_USEDEFAULT, CW_USEDEFAULT,
                                  780, 640, NULL, NULL,
                                  GetModuleHandleW(NULL), &app);
    if (!window) {
        sc_gui_file_log_close(&app.file_log);
        return 1;
    }

    UINT initial_dpi = sc_win32_get_dpi(window);
    SetWindowPos(window, NULL, 0, 0, sc_win32_scale(780, initial_dpi),
                 sc_win32_scale(640, initial_dpi),
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

    if (file_log_ok) {
        append_log(&app, L"GUI 已启动。日志文件：");
        append_log(&app, app.file_log.path);
    } else {
        set_status(&app, L"界面可用，但无法创建 .log 日志文件。");
    }

    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);

    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    sc_gui_file_log_close(&app.file_log);
    return (int) message.wParam;
}
