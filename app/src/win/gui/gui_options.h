#ifndef SC_GUI_OPTIONS_H
#define SC_GUI_OPTIONS_H

#include "common.h"
#include <stdbool.h>
#include <stddef.h>
#include <wchar.h>

#include "cli.h"
#include "gui_command.h"

enum sc_gui_option_group {
    SC_GUI_GROUP_ALL,
    SC_GUI_GROUP_SELECTED,
    SC_GUI_GROUP_DEVICE,
    SC_GUI_GROUP_VIDEO,
    SC_GUI_GROUP_AUDIO,
    SC_GUI_GROUP_CAMERA,
    SC_GUI_GROUP_RECORD,
    SC_GUI_GROUP_WINDOW,
    SC_GUI_GROUP_INPUT,
    SC_GUI_GROUP_DISPLAY,
    SC_GUI_GROUP_ADVANCED,
    SC_GUI_GROUP_COUNT,
};

/** 选项的中文展示信息。 */
struct sc_gui_option_help {
    const char *name; // CLI 选项名称
    enum sc_gui_option_group group; // 功能分类
    const wchar_t *label; // 简短中文功能名
    const wchar_t *help; // 操作说明与使用限制
    const wchar_t *suggestions; // 以竖线分隔的建议值，没有时为 NULL
};

/** 单个 CLI 选项的编辑状态。 */
struct sc_gui_option {
    struct sc_cli_option cli; // 只读解析器元数据
    const struct sc_gui_option_help *help; // 只读中文展示信息
    char *value; // 面板持有的 UTF-8 参数值，未填写时为 NULL
    bool enabled; // 是否将选项加入命令
    bool available; // 当前构建是否支持此选项
};

struct sc_gui_options {
    struct sc_gui_option *items; // 面板持有的选项状态数组
    size_t count; // 选项数量
};

/**
 * 为全部有说明的 CLI 长选项创建编辑状态。
 * @param options 选项集合。
 * @return 成功返回 true。
 */
bool
sc_gui_options_init(struct sc_gui_options *options);

/**
 * 释放选项状态及其参数值。
 * @param options 选项集合。
 */
void
sc_gui_options_destroy(struct sc_gui_options *options);

/**
 * 清除选项参数值并恢复未启用状态。
 * @param option 待恢复的选项状态。
 */
void
sc_gui_option_reset(struct sc_gui_option *option);

/**
 * 读取功能分类名称。
 * @param group 功能分类。
 * @return 只读中文分类名称。
 */
const wchar_t *
sc_gui_options_group_label(enum sc_gui_option_group group);

/**
 * 收集已启用的选项及其参数值。
 * @param options 选项集合。
 * @param output 输出数组，容量至少为选项总数。
 * @return 写入的选项数量。
 */
size_t
sc_gui_options_collect(const struct sc_gui_options *options,
                        struct sc_gui_command_option *output);

#endif
