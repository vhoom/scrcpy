#include "gui_options_view.h"

#include <commctrl.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

#include "gui_options.h"
#include "gui_text.h"
#include "gui_tooltip.h"
#include "util/str.h"
#include "win/win32_util.h"

#define SC_GUI_OPTIONS_CLASS L"ScrcpyOptionsView"

enum option_control_id {
    ID_SEARCH = 200,
    ID_GROUP,
    ID_OPTIONS,
    ID_ENABLED,
    ID_VALUE,
    ID_RESET,
    ID_RESET_ALL,
};

struct options_view {
    HWND window; // 参数面板容器
    HWND search_label; // 搜索框标签
    HWND search; // 中文与 CLI 关键词搜索框
    HWND groups; // 功能分类导航
    HWND list; // 匹配的功能列表
    HWND count; // 匹配和已启用的功能数量
    HWND title; // 当前选项标题
    HWND enabled; // 显式启用选项的复选框
    HWND value_label; // 参数格式与填写要求
    HWND value; // 可编辑的建议值下拉框
    HWND reset; // 恢复当前选项默认值的按钮
    HWND reset_all; // 恢复全部默认值的按钮
    HWND details; // 中文说明与完整 CLI 原文
    struct sc_gui_options options; // 可编辑的 CLI 选项状态
    struct sc_gui_tooltip tooltip; // 控件悬浮说明
    int selected; // 选项索引，无选择时为 -1
    bool updating; // 恢复控件状态时是否屏蔽编辑通知
};

/**
 * 创建参数面板的原生子控件。
 * @param view 参数面板状态。
 * @param cls 原生控件类名。
 * @param text 文本内容。
 * @param style 控件样式。
 * @param id 控件编号。
 * @return 子控件句柄，失败时为 NULL。
 */
static HWND
create_child(struct options_view *view, const wchar_t *cls,
              const wchar_t *text, DWORD style, int id) {
    return CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                           0, 0, 0, 0, view->window, (HMENU)(INT_PTR) id,
                           GetModuleHandleW(NULL), NULL);
}

/**
 * 读取控件文字并分配 UTF-16 字符串。
 * @param control 目标控件。
 * @return 新分配的文本，分配失败时为 NULL。
 */
static wchar_t *
read_text(HWND control) {
    int length = GetWindowTextLengthW(control);
    wchar_t *text = malloc(((size_t) length + 1) * sizeof(*text));
    if (text) {
        GetWindowTextW(control, text, length + 1);
    }
    return text;
}

/**
 * 忽略大小写匹配子串。
 * @param text 文本内容。
 * @param query 搜索关键词。
 * @return 文本包含关键词时返回 true。
 */
static bool
contains(const wchar_t *text, const wchar_t *query) {
    for (; *text; ++text) {
        size_t i = 0;
        while (query[i] && text[i]
                && towlower(text[i]) == towlower(query[i])) {
            ++i;
        }
        if (!query[i]) {
            return true;
        }
    }
    return !*query;
}

/**
 * 检查选项是否匹配分类与关键词。
 * @param option 选项信息。
 * @param group 功能分类。
 * @param query 搜索关键词。
 * @return 分类和关键词均匹配时返回 true。
 */
static bool
matches(const struct sc_gui_option *option, int group,
         const wchar_t *query) {
    int category = option->help ? option->help->group : SC_GUI_GROUP_ADVANCED;
    if (group == SC_GUI_GROUP_SELECTED) {
        if (!option->enabled) {
            return false;
        }
    } else if (group != SC_GUI_GROUP_ALL && group != category) {
        return false;
    }
    if (!*query || (option->help
            && (contains(option->help->label, query)
                || contains(option->help->help, query)))) {
        return true;
    }
    wchar_t *name = sc_str_to_wchars(option->cli.name);
    bool found = name && contains(name, query);
    free(name);
    return found;
}

/**
 * 显示选项的中文操作说明与 CLI 完整原文。
 * @param view 参数面板状态。
 * @param option 选项信息。
 */
static void
show_description(struct options_view *view,
                  const struct sc_gui_option *option) {
    const wchar_t *help = option->help ? option->help->help
        : L"此功能来自当前 CLI。勾选后启用，参数格式与命令行一致。";
    wchar_t *cli = sc_str_to_wchars(option->cli.text);
    if (!cli) {
        SetWindowTextW(view->details, help);
        return;
    }
    const wchar_t *note = option->available ? L""
        : L"当前 Windows 构建不支持此功能，不能启用。\r\n\r\n";
    size_t capacity = wcslen(help) + wcslen(cli) * 2 + wcslen(note) + 100;
    wchar_t *text = malloc(capacity * sizeof(*text));
    if (text) {
        wcscpy(text, note);
        wcscat(text, help);
        wcscat(text, L"\r\n\r\n未勾选时使用 CLI 默认行为。\r\n\r\nCLI 完整说明\r\n");
        size_t length = wcslen(text);
        for (const wchar_t *p = cli; *p; ++p) {
            if (*p == L'\n') {
                text[length++] = L'\r';
            }
            text[length++] = *p;
        }
        text[length] = L'\0';
        SetWindowTextW(view->details, text);
        free(text);
    }
    free(cli);
}

/**
 * 根据当前选项恢复详情控件状态。
 * @param view 参数面板状态。
 */
static void
load_selection(struct options_view *view) {
    view->updating = true;
    bool selected = view->selected >= 0;
    struct sc_gui_option *option = selected
        ? &view->options.items[view->selected] : NULL;
    EnableWindow(view->enabled, selected && option->available);
    EnableWindow(view->reset, selected);
    EnableWindow(view->value, selected && option->available
                 && option->cli.argdesc && option->enabled);
    SendMessageW(view->value, CB_RESETCONTENT, 0, 0);
    if (!selected) {
        SetWindowTextW(view->title, L"没有匹配的功能");
        SetWindowTextW(view->details, L"尝试其他关键词或分类。搜索支持中文功能名与 CLI 参数名。");
        SetWindowTextW(view->value_label, L"参数值");
        SetWindowTextW(view->value, L"");
        SendMessageW(view->enabled, BM_SETCHECK, BST_UNCHECKED, 0);
        view->updating = false;
        return;
    }
    wchar_t *name = sc_str_to_wchars(option->cli.name);
    wchar_t title[256];
    _snwprintf(title, ARRAY_LEN(title), L"%ls\r\n--%ls",
                option->help ? option->help->label : L"CLI 功能",
                name ? name : L"");
    SetWindowTextW(view->title, title);
    free(name);
    SendMessageW(view->enabled, BM_SETCHECK,
                  option->enabled ? BST_CHECKED : BST_UNCHECKED, 0);
    if (option->help && option->help->suggestions) {
        wchar_t *values = _wcsdup(option->help->suggestions);
        if (values) {
            wchar_t *value = values;
            while (value) {
                wchar_t *next = wcschr(value, L'|');
                if (next) {
                    *next++ = L'\0';
                }
                SendMessageW(view->value, CB_ADDSTRING, 0, (LPARAM) value);
                value = next;
            }
            free(values);
        }
    }
    wchar_t *value = sc_str_to_wchars(option->value ? option->value : "");
    SetWindowTextW(view->value, value ? value : L"");
    free(value);
    wchar_t *syntax = option->cli.argdesc
        ? sc_str_to_wchars(option->cli.argdesc) : NULL;
    wchar_t label[256];
    _snwprintf(label, ARRAY_LEN(label), L"%ls%ls",
        option->cli.argdesc
            ? (option->cli.optional_arg ? L"可选值，可留空：" : L"必填值：")
            : L"开关选项，无需填写参数", syntax ? syntax : L"");
    SetWindowTextW(view->value_label, label);
    free(syntax);
    show_description(view, option);
    view->updating = false;
}

/**
 * 重新填充筛选结果，尽量保留当前选项。
 * @param view 参数面板状态。
 */
static void
refresh_rows(struct options_view *view) {
    wchar_t *query = read_text(view->search);
    if (!query) {
        return;
    }
    int group = (int) SendMessageW(view->groups, LB_GETCURSEL, 0, 0);
    view->updating = true;
    SendMessageW(view->list, WM_SETREDRAW, FALSE, 0);
    SendMessageW(view->list, LVM_DELETEALLITEMS, 0, 0);
    int row = 0;
    int select_row = -1;
    size_t enabled = 0;
    for (size_t i = 0; i < view->options.count; ++i) {
        struct sc_gui_option *option = &view->options.items[i];
        enabled += option->enabled;
        if (!matches(option, group, query)) {
            continue;
        }
        wchar_t *name = sc_str_to_wchars(option->cli.name);
        LVITEMW item = {
            .mask = LVIF_TEXT | LVIF_PARAM,
            .iItem = row,
            .pszText = (LPWSTR) (option->help ? option->help->label : name),
            .lParam = (LPARAM) i,
        };
        SendMessageW(view->list, LVM_INSERTITEMW, 0, (LPARAM) &item);
        item.mask = LVIF_TEXT;
        item.iSubItem = 1;
        item.pszText = name;
        SendMessageW(view->list, LVM_SETITEMW, 0, (LPARAM) &item);
        free(name);
        wchar_t *value = sc_str_to_wchars(option->value ? option->value : "");
        item.iSubItem = 2;
        item.pszText = (LPWSTR) (!option->available ? L"不支持"
            : !option->enabled ? L"默认"
            : value && *value ? value : L"已启用");
        SendMessageW(view->list, LVM_SETITEMW, 0, (LPARAM) &item);
        free(value);
        if ((int) i == view->selected) {
            select_row = row;
        }
        ++row;
    }
    free(query);
    if (select_row < 0 && row) {
        select_row = 0;
    }
    view->selected = -1;
    if (select_row >= 0) {
        LVITEMW item = { .mask = LVIF_PARAM, .iItem = select_row };
        SendMessageW(view->list, LVM_GETITEMW, 0, (LPARAM) &item);
        view->selected = (int) item.lParam;
        item.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
        item.state = LVIS_SELECTED | LVIS_FOCUSED;
        SendMessageW(view->list, LVM_SETITEMSTATE, select_row, (LPARAM) &item);
        SendMessageW(view->list, LVM_ENSUREVISIBLE, select_row, FALSE);
    }
    SendMessageW(view->list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(view->list, NULL, TRUE);
    wchar_t count[128];
    _snwprintf(count, ARRAY_LEN(count), L"%d 项功能 · 已修改 %zu 项", row, enabled);
    SetWindowTextW(view->count, count);
    view->updating = false;
    load_selection(view);
}

/**
 * 更新所选行的值并通知主窗口。
 * @param view 参数面板状态。
 */
static void
notify_change(struct options_view *view) {
    PostMessageW(GetParent(view->window), SC_GUI_WM_OPTIONS_CHANGED, 0, 0);
    int row = (int) SendMessageW(view->list, LVM_GETNEXTITEM, (WPARAM) -1,
                                  LVNI_SELECTED);
    if (row >= 0 && view->selected >= 0) {
        struct sc_gui_option *option = &view->options.items[view->selected];
        wchar_t *value = sc_str_to_wchars(option->value ? option->value : "");
        LVITEMW item = {
            .iSubItem = 2,
            .pszText = (LPWSTR) (!option->enabled ? L"默认"
                : value && *value ? value : L"已启用"),
        };
        SendMessageW(view->list, LVM_SETITEMTEXTW, row, (LPARAM) &item);
        free(value);
    }
    size_t enabled = 0;
    for (size_t i = 0; i < view->options.count; ++i) {
        enabled += view->options.items[i].enabled;
    }
    wchar_t count[128];
    _snwprintf(count, ARRAY_LEN(count), L"%ld 项功能 · 已修改 %zu 项",
        (long) SendMessageW(view->list, LVM_GETITEMCOUNT, 0, 0), enabled);
    SetWindowTextW(view->count, count);
}

/**
 * 排列分类导航、功能列表与详情编辑区。
 * @param view 参数面板状态。
 */
static void
layout(struct options_view *view) {
    RECT rect;
    GetClientRect(view->window, &rect);
    UINT dpi = sc_win32_get_dpi(view->window);
    bool compact = rect.bottom < sc_win32_scale(390, dpi);
    int gap = sc_win32_scale(compact ? 8 : 12, dpi);
    int row = sc_win32_scale(compact ? 24 : 28, dpi);
    int nav = sc_win32_scale(136, dpi);
    int detail = (rect.right - nav - gap * 2) * 43 / 100;
    int list_x = nav + gap;
    int list_width = rect.right - list_x - detail - gap;
    int detail_x = list_x + list_width + gap;
    int top = row + gap;
    MoveWindow(view->search_label, 0, 0, nav, row, TRUE);
    MoveWindow(view->search, list_x, 0, list_width, row, TRUE);
    MoveWindow(view->reset_all, detail_x, 0, detail, row, TRUE);
    MoveWindow(view->groups, 0, top, nav, rect.bottom - top, TRUE);
    MoveWindow(view->list, list_x, top, list_width,
                rect.bottom - top - row, TRUE);
    MoveWindow(view->count, list_x, rect.bottom - row + 4, list_width, row - 4, TRUE);
    int title_height = compact ? sc_win32_scale(38, dpi) : row * 2;
    MoveWindow(view->title, detail_x, top, detail, title_height, TRUE);
    int y = top + title_height + gap;
    MoveWindow(view->enabled, detail_x, y, detail, row, TRUE);
    y += row + gap;
    MoveWindow(view->value_label, detail_x, y, detail, row, TRUE);
    y += row;
    MoveWindow(view->value, detail_x, y, detail, sc_win32_scale(280, dpi), TRUE);
    y += row + gap;
    MoveWindow(view->reset, detail_x, y, detail, row, TRUE);
    y += row + gap;
    MoveWindow(view->details, detail_x, y, detail, rect.bottom - y, TRUE);
    int first = list_width * 40 / 100;
    int second = list_width * 37 / 100;
    SendMessageW(view->list, LVM_SETCOLUMNWIDTH, 0, first);
    SendMessageW(view->list, LVM_SETCOLUMNWIDTH, 1, second);
    SendMessageW(view->list, LVM_SETCOLUMNWIDTH, 2,
                  list_width - first - second - sc_win32_scale(22, dpi));
    sc_gui_tooltip_set_dpi(&view->tooltip, dpi);
    HWND tips = (HWND) SendMessageW(view->list, LVM_GETTOOLTIPS, 0, 0);
    SendMessageW(tips, TTM_SETMAXTIPWIDTH, 0, sc_win32_scale(480, dpi));
    SendMessageW(tips, TTM_SETDELAYTIME, TTDT_AUTOPOP, 30000);
}

/**
 * 创建参数面板控件及其悬浮说明。
 * @param view 参数面板状态。
 * @return 全部必要控件创建成功时返回 true。
 */
static bool
create_controls(struct options_view *view) {
    view->search_label = create_child(view, L"STATIC", L"功能设置", 0, 0);
    view->search = create_child(view, L"EDIT", L"",
        WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, ID_SEARCH);
    SendMessageW(view->search, EM_SETCUEBANNER, FALSE,
        (LPARAM) L"搜索中文功能或 CLI 参数…");
    view->reset_all = create_child(view, L"BUTTON", L"恢复全部默认",
        BS_PUSHBUTTON | WS_TABSTOP, ID_RESET_ALL);
    view->groups = create_child(view, L"LISTBOX", L"",
        LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_TABSTOP | WS_VSCROLL, ID_GROUP);
    view->list = create_child(view, WC_LISTVIEWW, L"",
        WS_BORDER | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        ID_OPTIONS);
    SendMessageW(view->list, CCM_SETUNICODEFORMAT, TRUE, 0);
    SendMessageW(view->list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
        LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP);
    const wchar_t *columns[] = { L"功能", L"CLI 参数", L"当前设置" };
    for (size_t i = 0; i < ARRAY_LEN(columns); ++i) {
        LVCOLUMNW column = { .mask = LVCF_TEXT, .pszText = (LPWSTR) columns[i] };
        SendMessageW(view->list, LVM_INSERTCOLUMNW, i, (LPARAM) &column);
    }
    view->count = create_child(view, L"STATIC", L"", 0, 0);
    view->title = create_child(view, L"STATIC", L"", SS_LEFT, 0);
    view->enabled = create_child(view, L"BUTTON", L"启用此设置",
        BS_AUTOCHECKBOX | WS_TABSTOP, ID_ENABLED);
    view->value_label = create_child(view, L"STATIC", L"参数值", 0, 0);
    view->value = create_child(view, L"COMBOBOX", L"",
        CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP, ID_VALUE);
    SendMessageW(view->value, CB_LIMITTEXT, 16000, 0);
    view->reset = create_child(view, L"BUTTON", L"恢复此项默认",
        BS_PUSHBUTTON | WS_TABSTOP, ID_RESET);
    view->details = create_child(view, L"EDIT", L"",
        ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP, 0);
    HWND controls[] = { view->search_label, view->search, view->groups,
        view->list, view->count, view->title, view->enabled, view->value_label,
        view->value, view->reset, view->reset_all, view->details };
    for (size_t i = 0; i < ARRAY_LEN(controls); ++i) {
        if (!controls[i]) {
            return false;
        }
    }
    for (int i = 0; i < SC_GUI_GROUP_COUNT; ++i) {
        SendMessageW(view->groups, LB_ADDSTRING, 0,
            (LPARAM) sc_gui_options_group_label(i));
    }
    SendMessageW(view->groups, LB_SETCURSEL, SC_GUI_GROUP_ALL, 0);
    sc_gui_tooltip_init(&view->tooltip, view->window, sc_win32_get_dpi(view->window));
    sc_gui_tooltip_attach(&view->tooltip, view->search,
        L"输入中文功能名、用途或参数名，例如：录制、无线、video-codec。先选“全部功能”可搜索所有分类。");
    sc_gui_tooltip_attach(&view->tooltip, view->groups,
        L"按用途浏览功能。“已修改”显示启用的设置；未启用的功能沿用 CLI 默认行为。");
    sc_gui_tooltip_attach(&view->tooltip, view->enabled,
        L"勾选后把此项加入启动命令；带参数的功能还需在下面填写数值。取消勾选恢复 CLI 默认行为。");
    sc_gui_tooltip_attach(&view->tooltip, view->value,
        L"选择建议值或直接输入。数值单位、格式和限制见下方说明。路径无需手动加引号。修改后在下次启动或重启时生效。");
    sc_gui_tooltip_attach(&view->tooltip, view->reset,
        L"清除此功能的自定义值并取消启用；下次启动时使用 CLI 默认行为。");
    sc_gui_tooltip_attach(&view->tooltip, view->reset_all,
        L"清除全部自定义功能设置。当前运行会话继续使用原设置，直到应用并重启。");
    return true;
}

/**
 * 处理参数面板控件的编辑通知。
 * @param view 参数面板状态。
 * @param id 控件编号。
 * @param notification 控件通知编号。
 */
static void
handle_command(struct options_view *view, int id, int notification) {
    if (view->updating) {
        return;
    }
    if ((id == ID_SEARCH && notification == EN_CHANGE)
            || (id == ID_GROUP && notification == LBN_SELCHANGE)) {
        refresh_rows(view);
        return;
    }
    if (id == ID_RESET_ALL && notification == BN_CLICKED) {
        for (size_t i = 0; i < view->options.count; ++i) {
            sc_gui_option_reset(&view->options.items[i]);
        }
        refresh_rows(view);
        notify_change(view);
        return;
    }
    if (view->selected < 0) {
        return;
    }
    struct sc_gui_option *option = &view->options.items[view->selected];
    if (id == ID_ENABLED && notification == BN_CLICKED) {
        option->enabled = SendMessageW(view->enabled, BM_GETCHECK, 0, 0)
                          == BST_CHECKED && option->available;
        EnableWindow(view->value, option->enabled && option->cli.argdesc);
    } else if (id == ID_VALUE && (notification == CBN_EDITCHANGE
                                 || notification == CBN_SELCHANGE)) {
        wchar_t *text;
        if (notification == CBN_SELCHANGE) {
            LRESULT selected = SendMessageW(view->value, CB_GETCURSEL, 0, 0);
            LRESULT len = SendMessageW(view->value, CB_GETLBTEXTLEN, selected, 0);
            if (len == CB_ERR) {
                return;
            }
            text = malloc(((size_t) len + 1) * sizeof(*text));
            if (text) {
                SendMessageW(view->value, CB_GETLBTEXT, selected, (LPARAM) text);
            }
        } else {
            text = read_text(view->value);
        }
        if (!text) {
            return;
        }
        char *value = sc_str_from_wchars(text);
        free(text);
        if (!value) {
            return;
        }
        free(option->value);
        option->value = value;
    } else if (id == ID_RESET && notification == BN_CLICKED) {
        sc_gui_option_reset(option);
        load_selection(view);
    } else {
        return;
    }
    notify_change(view);
    if ((id == ID_ENABLED || id == ID_RESET)
            && SendMessageW(view->groups, LB_GETCURSEL, 0, 0)
               == SC_GUI_GROUP_SELECTED) {
        refresh_rows(view);
    }
}

/**
 * 处理参数面板消息并管理编辑状态生命周期。
 * @param window 接收消息的窗口。
 * @param message 消息编号或诊断内容。
 * @param wparam 消息的第一个参数。
 * @param lparam 消息的第二个参数。
 * @return 消息处理结果。
 */
static LRESULT CALLBACK
options_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    struct options_view *view = (void *) GetWindowLongPtrW(window, GWLP_USERDATA);
    if (message == WM_NCCREATE) {
        view = calloc(1, sizeof(*view));
        if (!view) {
            return FALSE;
        }
        view->window = window;
        view->selected = -1;
        SetWindowLongPtrW(window, GWLP_USERDATA, (LONG_PTR) view);
    }
    if (!view) {
        return DefWindowProcW(window, message, wparam, lparam);
    }
    switch (message) {
        case WM_CREATE:
            if (!sc_gui_options_init(&view->options) || !create_controls(view)) {
                return -1;
            }
            refresh_rows(view);
            return 0;
        case WM_SIZE:
            if (view->details) {
                layout(view);
            }
            return 0;
        case WM_COMMAND:
            handle_command(view, LOWORD(wparam), HIWORD(wparam));
            return 0;
        case WM_NOTIFY: {
            NMHDR *header = (NMHDR *) lparam;
            if (header->hwndFrom != view->list || view->updating) {
                break;
            }
            if (header->code == LVN_ITEMCHANGED) {
                NMLISTVIEW *change = (NMLISTVIEW *) lparam;
                if ((change->uChanged & LVIF_STATE)
                        && (change->uNewState & LVIS_SELECTED)) {
                    view->selected = (int) change->lParam;
                    load_selection(view);
                }
            } else if (header->code == LVN_GETINFOTIPW) {
                NMLVGETINFOTIPW *tip = (NMLVGETINFOTIPW *) lparam;
                LVITEMW item = { .mask = LVIF_PARAM, .iItem = tip->iItem };
                if (SendMessageW(view->list, LVM_GETITEMW, 0, (LPARAM) &item)) {
                    const struct sc_gui_option *option = &view->options.items[item.lParam];
                    const wchar_t *text = option->help ? option->help->help
                        : L"选择此功能，在右侧查看参数格式和完整说明。";
                    lstrcpynW(tip->pszText, text, tip->cchTextMax);
                }
            }
            return 0;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
            SetBkColor((HDC) wparam, GetSysColor(COLOR_WINDOW));
            return (LRESULT) GetSysColorBrush(COLOR_WINDOW);
        case WM_NCDESTROY:
            sc_gui_tooltip_destroy(&view->tooltip);
            sc_gui_options_destroy(&view->options);
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            free(view);
            break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

HWND
sc_gui_options_view_create(HWND parent) {
    WNDCLASSW cls = {
        .lpfnWndProc = options_proc,
        .hInstance = GetModuleHandleW(NULL),
        .hCursor = LoadCursorW(NULL, (LPCWSTR) IDC_ARROW),
        .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1),
        .lpszClassName = SC_GUI_OPTIONS_CLASS,
    };
    if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return NULL;
    }
    return CreateWindowExW(WS_EX_CONTROLPARENT, SC_GUI_OPTIONS_CLASS, L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 0, 0, parent, NULL,
        GetModuleHandleW(NULL), NULL);
}

void
sc_gui_options_view_set_font(HWND window, HFONT font) {
    for (HWND child = GetWindow(window, GW_CHILD); child;
            child = GetWindow(child, GW_HWNDNEXT)) {
        SendMessageW(child, WM_SETFONT, (WPARAM) font, TRUE);
    }
    struct options_view *view = (void *) GetWindowLongPtrW(window, GWLP_USERDATA);
    if (view) {
        layout(view);
    }
}

char *
sc_gui_options_view_build_command(HWND window, const char *executable,
                                   const char *serial) {
    struct options_view *view = (void *) GetWindowLongPtrW(window, GWLP_USERDATA);
    struct sc_gui_command_option *options =
        malloc((view->options.count + 1) * sizeof(*options));
    if (!options) {
        return NULL;
    }
    size_t count = sc_gui_options_collect(&view->options, options);
    bool selected_device = *serial != '\0';
    for (size_t i = 0; i < count && selected_device; ++i) {
        if (!strcmp(options[i].name, "serial")
                || !strcmp(options[i].name, "select-usb")
                || !strcmp(options[i].name, "select-tcpip")
                || (!strcmp(options[i].name, "tcpip")
                    && options[i].value && *options[i].value)) {
            selected_device = false;
        }
    }
    if (selected_device) {
        options[count++] = (struct sc_gui_command_option) {
            .name = "serial", .value = serial,
        };
    }
    char *command = sc_gui_command_build(executable, options, count);
    free(options);
    return command;
}
