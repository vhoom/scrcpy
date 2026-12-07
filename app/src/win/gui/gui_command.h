#ifndef SC_GUI_COMMAND_H
#define SC_GUI_COMMAND_H

#include "common.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * 一项显式选择的 CLI 选项。
 */
struct sc_gui_command_option {
    const char *name; // 不带前导短横线的长选项名称
    const char *value; // UTF-8 参数值；开关或省略参数时为 NULL
};

/**
 * 构建 scrcpy 子进程的 Windows 命令行。
 *
 * @param executable UTF-8 可执行文件路径。
 * @param options 选项集合。
 * @param count 选项数量。
 * @return 新分配的 UTF-8 命令行，分配失败时为 NULL。
 */
char *
sc_gui_command_build(const char *executable,
                     const struct sc_gui_command_option *options,
                     size_t count);

#endif
