#ifndef SCRCPY_CLI_H
#define SCRCPY_CLI_H

#include "common.h"

#include <stdbool.h>
#include <stddef.h>

#include "options.h"

enum sc_pause_on_exit {
    SC_PAUSE_ON_EXIT_UNDEFINED,
    SC_PAUSE_ON_EXIT_TRUE,
    SC_PAUSE_ON_EXIT_FALSE,
    SC_PAUSE_ON_EXIT_IF_ERROR,
};

struct scrcpy_cli_args {
    struct scrcpy_options opts;
    bool help;
    bool version;
    enum sc_pause_on_exit pause_on_exit;
};

/** 有公开说明的 CLI 长选项信息。 */
struct sc_cli_option {
    const char *name; // 不带前导短横线的长选项名称
    const char *argdesc; // 参数值格式，开关选项为 NULL
    const char *text; // 完整 CLI 帮助原文
    bool optional_arg; // 参数值是否可省略
};

/**
 * 读取解析器选项表中的长选项说明。
 *
 * @param index 从零开始的选项索引。
 * @param option 选项信息。
 * @return 索引存在时返回 true，超出选项表时返回 false。
 */
bool
sc_cli_get_option(size_t index, struct sc_cli_option *option);

void
scrcpy_print_usage(const char *arg0);

bool
scrcpy_parse_args(struct scrcpy_cli_args *args, int argc, char *argv[]);

#ifdef SC_TEST
bool
sc_parse_shortcut_mods(const char *s, uint8_t *shortcut_mods);
#endif

#endif
