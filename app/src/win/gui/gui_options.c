#include "gui_options.h"

#include <stdlib.h>
#include <string.h>

#define HELP(name, group, label, text, values) \
    { name, SC_GUI_GROUP_ ## group, L ## label, L ## text, values }

static const struct sc_gui_option_help help[] = {
#include "gui_options_help.inc"
};

/**
 * 查找选项对应的中文展示信息。
 * @param name CLI 长选项名称。
 * @return 只读中文信息，尚未本地化时为 NULL。
 */
static const struct sc_gui_option_help *
find_help(const char *name) {
    for (size_t i = 0; i < ARRAY_LEN(help); ++i) {
        if (!strcmp(help[i].name, name)) {
            return &help[i];
        }
    }
    return NULL;
}

bool
sc_gui_options_init(struct sc_gui_options *options) {
    *options = (struct sc_gui_options) {0};
    struct sc_cli_option cli;
    size_t count = 0;
    while (sc_cli_get_option(count, &cli)) {
        ++count;
    }
    options->items = calloc(count, sizeof(*options->items));
    if (!options->items) {
        return false;
    }
    options->count = count;
    for (size_t i = 0; i < count; ++i) {
        struct sc_gui_option *option = &options->items[i];
        sc_cli_get_option(i, &option->cli);
        option->help = find_help(option->cli.name);
        option->available = strncmp(option->cli.name, "v4l2-", 5) != 0;
#ifndef HAVE_USB
        if (!strcmp(option->cli.name, "otg")) {
            option->available = false;
        }
#endif
    }
    return true;
}

void
sc_gui_options_destroy(struct sc_gui_options *options) {
    for (size_t i = 0; i < options->count; ++i) {
        sc_gui_option_reset(&options->items[i]);
    }
    free(options->items);
    *options = (struct sc_gui_options) {0};
}

void
sc_gui_option_reset(struct sc_gui_option *option) {
    free(option->value);
    option->value = NULL;
    option->enabled = false;
}

const wchar_t *
sc_gui_options_group_label(enum sc_gui_option_group group) {
    static const wchar_t *labels[] = {
        L"全部功能", L"已修改", L"设备与连接", L"画面与编码",
        L"声音", L"相机", L"录制", L"窗口", L"键鼠与手柄",
        L"虚拟屏幕与应用", L"高级与诊断",
    };
    return group < SC_GUI_GROUP_COUNT ? labels[group] : L"高级与诊断";
}

size_t
sc_gui_options_collect(const struct sc_gui_options *options,
                        struct sc_gui_command_option *output) {
    size_t count = 0;
    for (size_t i = 0; i < options->count; ++i) {
        const struct sc_gui_option *option = &options->items[i];
        if (option->enabled && option->available) {
            output[count++] = (struct sc_gui_command_option) {
                .name = option->cli.name,
                .value = option->cli.argdesc
                       && (!option->cli.optional_arg
                           || (option->value && *option->value))
                       ? (option->value ? option->value : "") : NULL,
            };
        }
    }
    return count;
}
