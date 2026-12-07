#ifndef SC_GUI_TOOLTIP_H
#define SC_GUI_TOOLTIP_H

#include "common.h"

#include <stdbool.h>
#include <windows.h>

/**
 * 管理同一界面的原生工具提示窗口。
 */
struct sc_gui_tooltip {
    HWND window; // 界面持有的工具提示窗口
};

/**
 * 创建界面共用的工具提示窗口。
 *
 * @param tooltip 工具提示状态。
 * @param owner 所属窗口。
 * @param dpi 窗口 DPI。
 * @return 工具提示窗口创建成功时返回 true。
 */
bool
sc_gui_tooltip_init(struct sc_gui_tooltip *tooltip, HWND owner, UINT dpi);

/**
 * 按窗口 DPI 调整工具提示宽度。
 *
 * @param tooltip 工具提示状态。
 * @param dpi 窗口 DPI。
 */
void
sc_gui_tooltip_set_dpi(struct sc_gui_tooltip *tooltip, UINT dpi);

/**
 * 为控件及组合框内部输入框绑定悬浮说明。
 *
 * @param tooltip 工具提示状态。
 * @param control 目标控件。
 * @param text 文本内容。
 * @return 悬浮说明绑定成功时返回 true。
 */
bool
sc_gui_tooltip_attach(struct sc_gui_tooltip *tooltip, HWND control,
                      const wchar_t *text);

/**
 * 销毁工具提示窗口。
 *
 * @param tooltip 工具提示状态。
 */
void
sc_gui_tooltip_destroy(struct sc_gui_tooltip *tooltip);

#endif
