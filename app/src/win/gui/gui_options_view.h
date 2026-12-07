#ifndef SC_GUI_OPTIONS_VIEW_H
#define SC_GUI_OPTIONS_VIEW_H

#include "common.h"
#include <windows.h>

#define SC_GUI_WM_OPTIONS_CHANGED (WM_APP + 40)

/**
 * 创建按用途分类的 CLI 参数面板。
 * @param parent 接收设置变更通知的父窗口。
 * @return 子窗口句柄，初始化失败时为 NULL。
 */
HWND
sc_gui_options_view_create(HWND parent);

/**
 * 应用界面字体并重新计算 DPI 布局。
 * @param window 接收消息的窗口。
 * @param font 界面字体句柄。
 */
void
sc_gui_options_view_set_font(HWND window, HFONT font);

/**
 * 根据参数面板和设备选择构建命令。
 * @param window 接收消息的窗口。
 * @param executable UTF-8 可执行文件路径。
 * @param serial UTF-8 设备序列号，空字符串表示自动选择。
 * @return 新分配且已引用的命令行，分配失败时为 NULL。
 */
char *
sc_gui_options_view_build_command(HWND window, const char *executable,
                                   const char *serial);

#endif
