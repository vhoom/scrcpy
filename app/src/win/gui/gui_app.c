#include "gui_app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <commctrl.h>
#include <SDL3/SDL_log.h>

#include "cli.h"
#include "gui_options_view.h"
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
    SC_GUI_ID_COPY_COMMAND,
    SC_GUI_ID_START,
    SC_GUI_ID_STOP,
};

struct sc_gui_app {
    HWND window; // 主窗口
    HFONT font; // 按 DPI 缩放的界面字体
    HFONT mono_font; // 日志字体

    HWND device_label;
    HWND device_combo;
    HWND refresh_button;
    HWND heading; // 界面标题
    HWND hint; // 基础操作提示
    HWND options_view; // 分类参数面板
    HWND command_label; // 命令预览标题
    HWND command_edit; // 当前命令预览
    HWND copy_button; // 复制命令按钮
    HWND log_label;
    HWND log_edit;
    HWND status_label;
    HWND start_button;
    HWND stop_button;

    struct sc_gui_device_list devices; // 当前 ADB 扫描结果
    struct sc_gui_process process; // 当前 scrcpy 子进程
    struct sc_gui_file_log file_log; // 日志文件
    struct sc_gui_tooltip tooltip; // 控件悬浮说明
};

/**
 * 替换界面字体。
 *
 * @param slot 待替换的字体槽位。
 * @param font 界面字体句柄。
 */
static void
replace_font(HFONT *slot, HFONT font) {
    if (*slot) {
        DeleteObject(*slot);
    }
    *slot = font;
}

/**
 * 按窗口 DPI 创建界面与日志字体。
 *
 * @param app 主界面状态。
 * @param dpi 窗口 DPI。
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
 * 将当前字体应用到子控件。
 *
 * @param app 主界面状态。
 */
static void
apply_fonts(struct sc_gui_app *app) {
    HWND controls[] = {
        app->device_label, app->device_combo, app->refresh_button,
        app->heading, app->hint, app->command_label, app->copy_button,
        app->log_label, app->status_label, app->start_button,
        app->stop_button,
    };
    for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i) {
        SendMessageW(controls[i], WM_SETFONT, (WPARAM) app->font, TRUE);
    }
    SendMessageW(app->log_edit, WM_SETFONT, (WPARAM) app->mono_font, TRUE);
    SendMessageW(app->command_edit, WM_SETFONT, (WPARAM) app->mono_font, TRUE);
    sc_gui_options_view_set_font(app->options_view, app->font);
}

/**
 * 创建主界面的原生子控件。
 *
 * @param app 主界面状态。
 * @param class_name Win32 控件类名。
 * @param text 文本内容。
 * @param style 控件样式。
 * @param ex_style 扩展窗口样式。
 * @param id 控件编号。
 * @return 新控件句柄，失败时为 NULL。
 */
static HWND
create_control(struct sc_gui_app *app, const wchar_t *class_name,
               const wchar_t *text, DWORD style, DWORD ex_style, int id) {
    return CreateWindowExW(ex_style, class_name, text, WS_CHILD | WS_VISIBLE
                           | style, 0, 0, 0, 0, app->window,
                           (HMENU)(INT_PTR) id, GetModuleHandleW(NULL), NULL);
}

/**
 * 为操作控件绑定中文悬浮说明。
 *
 * @param app 主界面状态。
 * @return 工具提示及绑定均创建成功时返回 true。
 */
static bool
create_control_tooltips(struct sc_gui_app *app) {
    if (!sc_gui_tooltip_init(&app->tooltip, app->window,
                            sc_win32_get_dpi(app->window))) {
        return false;
    }

    const struct {
        HWND control; // 接收说明的控件
        const wchar_t *text; // 持续有效的悬浮文字
    } entries[] = {
        { app->device_combo,
          L"选择要连接的设备；只连接一台设备时可保留“自动选择”。" },
        { app->refresh_button,
          L"重新扫描 USB 和无线 ADB 设备。当前会话不会因此重启。" },
        { app->command_edit,
          L"这里实时显示当前设置对应的 CLI 命令。未启用的设置使用 CLI 默认行为。" },
        { app->copy_button,
          L"复制当前命令，可粘贴到终端执行。中文路径和空格会自动加引号。" },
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
 * 创建主窗口的全部子控件。
 *
 * @param app 主界面状态。
 * @return 全部必要控件创建成功时返回 true。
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
    app->heading = create_control(app, L"STATIC", L"scrcpy · 连接与投影",
                                  SS_LEFT, 0, 0);
    app->hint = create_control(app, L"STATIC",
        L"选择设备 → 按分类查找功能 → 勾选并填写 → 启动。鼠标停留可查看操作说明。",
        SS_LEFT, 0, 0);
    app->options_view = sc_gui_options_view_create(app->window);
    app->command_label = create_control(app, L"STATIC", L"启动命令（实时预览）",
                                         SS_LEFT, 0, 0);
    app->command_edit = create_control(app, L"EDIT", L"",
        ES_READONLY | ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, 0);
    app->copy_button = create_control(app, L"BUTTON", L"复制命令",
        BS_PUSHBUTTON | WS_TABSTOP, 0, SC_GUI_ID_COPY_COMMAND);
    app->log_label = create_control(app, L"STATIC", L"运行日志",
                                    SS_LEFT, 0, 0);
    app->log_edit = create_control(app, L"EDIT", L"",
                                   ES_MULTILINE | ES_AUTOVSCROLL
                                   | ES_READONLY | WS_VSCROLL | WS_TABSTOP,
                                   WS_EX_CLIENTEDGE, 0);
    app->status_label = create_control(app, L"STATIC",
                                       L"就绪。未启用的设置使用 CLI 默认值。",
                                       SS_LEFT | SS_PATHELLIPSIS, 0, 0);
    app->start_button = create_control(app, L"BUTTON", L"启动",
                                       BS_DEFPUSHBUTTON | WS_TABSTOP, 0,
                                       SC_GUI_ID_START);
    app->stop_button = create_control(app, L"BUTTON", L"停止",
                                      BS_PUSHBUTTON | WS_TABSTOP, 0,
                                      SC_GUI_ID_STOP);

    EnableWindow(app->stop_button, FALSE);
    SendMessageW(app->log_edit, EM_SETLIMITTEXT, 4 * 1024 * 1024, 0);
    SendMessageW(app->command_edit, EM_SETLIMITTEXT, 32767, 0);

    bool ok = app->device_label && app->device_combo && app->refresh_button
           && app->heading && app->hint && app->options_view
           && app->command_label && app->command_edit && app->copy_button
           && app->log_label && app->log_edit && app->status_label
           && app->start_button && app->stop_button;
    if (!ok) {
        return false;
    }

    update_fonts(app, sc_win32_get_dpi(app->window));
    apply_fonts(app);
    if (!create_control_tooltips(app)) {
        SetWindowTextW(app->status_label, L"界面可用，但功能提示不可用。");
    }
    return true;
}

/**
 * 根据客户区大小排列控件。
 *
 * @param app 主界面状态。
 */
static void
layout_controls(struct sc_gui_app *app) {
    RECT rect;
    GetClientRect(app->window, &rect);
    UINT dpi = sc_win32_get_dpi(app->window);
    bool compact = rect.bottom < sc_win32_scale(760, dpi);
    int margin = sc_win32_scale(compact ? 10 : 20, dpi);
    int gap = sc_win32_scale(compact ? 8 : 10, dpi);
    int row = sc_win32_scale(compact ? 24 : 28, dpi);
    int button = sc_win32_scale(112, dpi);
    int width = rect.right - margin * 2;
    int y = margin;
    ShowWindow(app->heading, compact ? SW_HIDE : SW_SHOW);
    ShowWindow(app->hint, compact ? SW_HIDE : SW_SHOW);
    if (!compact) {
        MoveWindow(app->heading, margin, y, width, row, TRUE);
        y += row;
        MoveWindow(app->hint, margin, y, width, row, TRUE);
        y += row;
    }
    y += gap;
    int label = sc_win32_scale(58, dpi);
    MoveWindow(app->device_label, margin, y, label, row, TRUE);
    MoveWindow(app->device_combo, margin + label, y,
                width - label - button - gap, sc_win32_scale(220, dpi), TRUE);
    MoveWindow(app->refresh_button, rect.right - margin - button, y, button, row, TRUE);
    y += row + gap * 2;
    int footer_y = rect.bottom - margin - row;
    int log_height = sc_win32_scale(compact ? 50 : 110, dpi);
    int log_y = footer_y - gap - log_height;
    int command_y = log_y - gap - row * 3;
    MoveWindow(app->options_view, margin, y, width, command_y - gap - y, TRUE);
    MoveWindow(app->command_label, margin, command_y, width, row, TRUE);
    command_y += row;
    MoveWindow(app->command_edit, margin, command_y, width - button - gap, row, TRUE);
    MoveWindow(app->copy_button, rect.right - margin - button, command_y, button, row, TRUE);
    MoveWindow(app->log_label, margin, command_y + row + gap, width, row - gap, TRUE);
    MoveWindow(app->log_edit, margin, log_y, width, log_height, TRUE);
    MoveWindow(app->status_label, margin, footer_y, width - button * 2 - gap * 2, row, TRUE);
    MoveWindow(app->stop_button, rect.right - margin - button * 2 - gap,
                footer_y, button, row, TRUE);
    MoveWindow(app->start_button, rect.right - margin - button, footer_y, button, row, TRUE);
}

/**
 * 向只读日志框追加文本并写入日志文件。
 *
 * @param app 主界面状态。
 * @param text 文本内容。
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
 * 将 UTF-8 文本中的非空行追加到日志。
 *
 * @param app 主界面状态。
 * @param text 文本内容。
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
 * 更新底部状态文字。
 *
 * @param app 主界面状态。
 * @param text 文本内容。
 */
static void
set_status(struct sc_gui_app *app, const wchar_t *text) {
    SetWindowTextW(app->status_label, text);
}

/**
 * 读取输入控件内容并转换为 UTF-8。
 *
 * @param control 目标控件。
 * @return 新分配的 UTF-8 文本，失败时为 NULL。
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
 * 刷新 ADB 设备并更新设备列表。
 *
 * @param app 主界面状态。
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
 * 读取所选设备的序列号，移除状态后缀。
 *
 * @param app 主界面状态。
 * @return 新分配的设备序列号，自动选择时为空字符串。
 */
static char *
read_selected_serial(struct sc_gui_app *app) {
    int selected = (int) SendMessageW(app->device_combo, CB_GETCURSEL, 0, 0);
    if (selected == 0) {
        return strdup("");
    }
    if (selected == CB_ERR) {
        return read_control_utf8(app->device_combo);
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
 * 根据会话状态更新启动与停止按钮。
 *
 * @param app 主界面状态。
 */
static void
update_session_controls(struct sc_gui_app *app) {
    bool running = app->process.running;
    EnableWindow(app->stop_button, running);
    SetWindowTextW(app->start_button, running ? L"应用并重启" : L"启动");
}

/**
 * 根据设备选择和功能设置更新命令预览。
 * @param app 主界面状态。
 */
static void
update_command_preview(struct sc_gui_app *app) {
    char *serial = read_selected_serial(app);
    if (!serial) {
        return;
    }
    char *command = sc_gui_options_view_build_command(app->options_view,
                                                      "scrcpy.exe", serial);
    free(serial);
    if (command) {
        wchar_t *wide = sc_str_to_wchars(command);
        if (wide) {
            SetWindowTextW(app->command_edit, wide);
            free(wide);
        }
        free(command);
    }
}

/**
 * 将参数检查诊断追加到界面和文件日志。
 * @param userdata 接收诊断的主界面状态。
 * @param category SDL 日志分类。
 * @param priority SDL 日志级别。
 * @param message 消息编号或诊断内容。
 */
static void SDLCALL
validation_log(void *userdata, int category, SDL_LogPriority priority,
                const char *message) {
    (void) category;
    (void) priority;
    append_utf8_lines(userdata, message);
}

/**
 * 使用 CLI 解析器检查参数和选项组合。
 * @param app 主界面状态。
 * @param command 已按 Windows 规则引用的 UTF-16 命令行。
 * @return 参数值与组合均合法时返回 true。
 */
static bool
validate_command(struct sc_gui_app *app, const wchar_t *command) {
    int argc;
    wchar_t **wide = CommandLineToArgvW(command, &argc);
    if (!wide) {
        return false;
    }
    char **argv = calloc((size_t) argc + 1, sizeof(*argv));
    if (!argv) {
        LocalFree(wide);
        return false;
    }
    bool ok = true;
    for (int i = 0; i < argc; ++i) {
        argv[i] = sc_str_from_wchars(wide[i]);
        if (!argv[i]) {
            ok = false;
            break;
        }
    }
    LocalFree(wide);
    if (ok) {
        SDL_LogOutputFunction previous;
        void *userdata;
        SDL_GetLogOutputFunction(&previous, &userdata);
        SDL_SetLogOutputFunction(validation_log, app);
        struct scrcpy_cli_args args = { .opts = scrcpy_options_default };
        ok = scrcpy_parse_args(&args, argc, argv);
        SDL_SetLogOutputFunction(previous, userdata);
    }
    for (int i = 0; i < argc; ++i) {
        free(argv[i]);
    }
    free(argv);
    return ok;
}

/**
 * 将预览命令以 Unicode 文本复制到剪贴板。
 * @param app 主界面状态。
 */
static void
copy_command(struct sc_gui_app *app) {
    size_t size = ((size_t) GetWindowTextLengthW(app->command_edit) + 1)
                  * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!memory) {
        return;
    }
    wchar_t *text = GlobalLock(memory);
    if (!text) {
        GlobalFree(memory);
        return;
    }
    GetWindowTextW(app->command_edit, text, (int) (size / sizeof(wchar_t)));
    GlobalUnlock(memory);
    bool copied = false;
    if (OpenClipboard(app->window)) {
        if (EmptyClipboard()) {
            copied = SetClipboardData(CF_UNICODETEXT, memory) != NULL;
        }
        CloseClipboard();
    }
    if (!copied) {
        GlobalFree(memory);
    }
    set_status(app, copied ? L"启动命令已复制。" : L"无法访问剪贴板，请重试。");
}

/**
 * 构建并检查当前参数，然后启动或重启会话。
 * @param app 主界面状态。
 */
static void
start_session(struct sc_gui_app *app) {
    char *serial = read_selected_serial(app);
    wchar_t executable_w[32768];
    DWORD length = GetModuleFileNameW(NULL, executable_w, ARRAY_LEN(executable_w));
    if (!serial || !length || length >= ARRAY_LEN(executable_w)) {
        free(serial);
        set_status(app, L"无法读取启动参数。");
        return;
    }
    char *executable = sc_str_from_wchars(executable_w);
    char *command = executable
        ? sc_gui_options_view_build_command(app->options_view, executable, serial)
        : NULL;
    free(serial);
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

    if (wcslen(command_w) >= 32767 || !validate_command(app, command_w)) {
        append_log(app, L"参数检查失败。请查看上方诊断；当前会话保持运行。");
        set_status(app, L"参数无效或命令过长，请检查日志并修改设置。");
        free(command_w);
        free(command);
        return;
    }
    if (app->process.running) {
        append_log(app, L"正在应用新设置并重启会话。");
        sc_gui_process_stop(&app->process);
        update_session_controls(app);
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
 * 停止当前运行的 scrcpy 子进程。
 *
 * @param app 主界面状态。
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
 * 处理主窗口控件的操作通知。
 *
 * @param app 主界面状态。
 * @param id 控件编号。
 * @param notification 控件通知编号。
 */
static void
handle_command(struct sc_gui_app *app, int id, int notification) {
    if (id == SC_GUI_ID_DEVICE
            && (notification == CBN_SELCHANGE || notification == CBN_EDITCHANGE)) {
        update_command_preview(app);
        return;
    }
    if (notification != BN_CLICKED) {
        return;
    }

    switch (id) {
        case SC_GUI_ID_REFRESH:
            refresh_devices(app);
            update_command_preview(app);
            break;
        case SC_GUI_ID_COPY_COMMAND:
            copy_command(app);
            break;
        case SC_GUI_ID_START:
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
 * 将窗口矩形限制在所在显示器的可用工作区内。
 * @param window 需要调整的窗口。
 * @param rect 期望的屏幕坐标与窗口大小。
 */
static void
set_window_bounds(HWND window, RECT rect) {
    MONITORINFO monitor = { .cbSize = sizeof(monitor) };
    if (GetMonitorInfoW(MonitorFromRect(&rect, MONITOR_DEFAULTTONEAREST),
                        &monitor)) {
        int width = rect.right - rect.left;
        int height = rect.bottom - rect.top;
        int work_width = monitor.rcWork.right - monitor.rcWork.left;
        int work_height = monitor.rcWork.bottom - monitor.rcWork.top;
        if (width > work_width) {
            width = work_width;
        }
        if (height > work_height) {
            height = work_height;
        }
        if (rect.left < monitor.rcWork.left) {
            rect.left = monitor.rcWork.left;
        } else if (rect.left + width > monitor.rcWork.right) {
            rect.left = monitor.rcWork.right - width;
        }
        if (rect.top < monitor.rcWork.top) {
            rect.top = monitor.rcWork.top;
        } else if (rect.top + height > monitor.rcWork.bottom) {
            rect.top = monitor.rcWork.bottom - height;
        }
        rect.right = rect.left + width;
        rect.bottom = rect.top + height;
    }
    SetWindowPos(window, NULL, rect.left, rect.top,
                  rect.right - rect.left, rect.bottom - rect.top,
                  SWP_NOZORDER | SWP_NOACTIVATE);
}

/**
 * 处理主窗口消息与子进程通知。
 *
 * @param window 接收消息的窗口。
 * @param message 消息编号或诊断内容。
 * @param wparam 消息的第一个参数。
 * @param lparam 消息的第二个参数。
 * @return 消息处理结果。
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
            update_command_preview(app);
            return 0;
        case WM_SIZE:
            if (app && wparam != SIZE_MINIMIZED) {
                layout_controls(app);
            }
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO *info = (MINMAXINFO *) lparam;
            UINT dpi = app ? sc_win32_get_dpi(window) : 96;
            MONITORINFO monitor = { .cbSize = sizeof(monitor) };
            GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST),
                            &monitor);
            int work_width = monitor.rcWork.right - monitor.rcWork.left;
            int work_height = monitor.rcWork.bottom - monitor.rcWork.top;
            int min_width = sc_win32_scale(1040, dpi);
            int min_height = sc_win32_scale(740, dpi);
            info->ptMinTrackSize.x = work_width > 0 && work_width < min_width
                ? work_width : min_width;
            info->ptMinTrackSize.y = work_height > 0 && work_height < min_height
                ? work_height : min_height;
            return 0;
        }
        case WM_DPICHANGED: {
            if (!app) {
                break;
            }
            RECT *suggested = (RECT *) lparam;
            set_window_bounds(window, *suggested);
            update_fonts(app, HIWORD(wparam));
            sc_gui_tooltip_set_dpi(&app->tooltip, HIWORD(wparam));
            apply_fonts(app);
            layout_controls(app);
            return 0;
        }
        case SC_GUI_WM_OPTIONS_CHANGED:
            update_command_preview(app);
            return 0;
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
            SetBkMode((HDC) wparam, TRANSPARENT);
            SetTextColor((HDC) wparam, GetSysColor(COLOR_WINDOWTEXT));
            SetBkColor((HDC) wparam, GetSysColor(COLOR_WINDOW));
            return (LRESULT) GetSysColorBrush(COLOR_WINDOW);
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
                                  1180, 900, NULL, NULL,
                                  GetModuleHandleW(NULL), &app);
    if (!window) {
        sc_gui_file_log_close(&app.file_log);
        return 1;
    }

    UINT initial_dpi = sc_win32_get_dpi(window);
    RECT initial_bounds;
    GetWindowRect(window, &initial_bounds);
    initial_bounds.right = initial_bounds.left + sc_win32_scale(1180, initial_dpi);
    initial_bounds.bottom = initial_bounds.top + sc_win32_scale(900, initial_dpi);
    set_window_bounds(window, initial_bounds);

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
