#include "gui_command.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct command_buffer {
    char *data; // 正在构建的 UTF-8 命令行
    size_t len; // 已使用的字节数
    size_t capacity; // 缓冲区容量
};

/**
 * 扩容命令缓冲区以容纳追加内容。
 *
 * @param buffer 命令缓冲区。
 * @param extra 需要追加的字节数。
 * @return 成功返回 true，分配失败返回 false。
 */
static bool
command_buffer_reserve(struct command_buffer *buffer, size_t extra) {
    if (buffer->len + extra + 1 <= buffer->capacity) {
        return true;
    }

    size_t capacity = buffer->capacity ? buffer->capacity : 64;
    while (capacity < buffer->len + extra + 1) {
        capacity *= 2;
    }

    char *data = realloc(buffer->data, capacity);
    if (!data) {
        return false;
    }

    buffer->data = data;
    buffer->capacity = capacity;
    return true;
}

/**
 * 向命令缓冲区追加字节。
 *
 * @param buffer 命令缓冲区。
 * @param data 需要追加的字节。
 * @param len 需要追加的字节数。
 * @return 成功返回 true，分配失败返回 false。
 */
static bool
command_buffer_append(struct command_buffer *buffer, const char *data,
                      size_t len) {
    if (!command_buffer_reserve(buffer, len)) {
        return false;
    }

    memcpy(buffer->data + buffer->len, data, len);
    buffer->len += len;
    buffer->data[buffer->len] = '\0';
    return true;
}

/**
 * 按 Windows 参数规则引用并追加单个参数。
 *
 * @param buffer 命令缓冲区。
 * @param arg 需要引用的 UTF-8 参数。
 * @return 成功返回 true，分配失败返回 false。
 */
static bool
command_buffer_append_argument(struct command_buffer *buffer, const char *arg) {
    bool quote = !*arg || strpbrk(arg, " \t\n\v\"") != NULL;
    if (!quote) {
        if (buffer->len && !command_buffer_append(buffer, " ", 1)) {
            return false;
        }
        return command_buffer_append(buffer, arg, strlen(arg));
    }

    if (buffer->len && !command_buffer_append(buffer, " ", 1)) {
        return false;
    }
    if (!command_buffer_append(buffer, "\"", 1)) {
        return false;
    }

    size_t backslashes = 0;
    for (const char *p = arg; *p; ++p) {
        if (*p == '\\') {
            ++backslashes;
            continue;
        }

        if (*p == '"') {
            size_t count = backslashes * 2 + 1;
            for (size_t i = 0; i < count; ++i) {
                if (!command_buffer_append(buffer, "\\", 1)) {
                    return false;
                }
            }
            if (!command_buffer_append(buffer, "\"", 1)) {
                return false;
            }
            backslashes = 0;
            continue;
        }

        for (size_t i = 0; i < backslashes; ++i) {
            if (!command_buffer_append(buffer, "\\", 1)) {
                return false;
            }
        }
        backslashes = 0;
        if (!command_buffer_append(buffer, p, 1)) {
            return false;
        }
    }

    size_t trailing = backslashes * 2;
    for (size_t i = 0; i < trailing; ++i) {
        if (!command_buffer_append(buffer, "\\", 1)) {
            return false;
        }
    }
    return command_buffer_append(buffer, "\"", 1);
}

/**
 * 追加长选项名称及其可选值。
 *
 * @param buffer 命令缓冲区。
 * @param prefix 不带前导短横线的选项名称。
 * @param value UTF-8 参数值，为 NULL 时省略值。
 * @return 成功返回 true，分配失败返回 false。
 */
static bool
command_buffer_append_option(struct command_buffer *buffer, const char *prefix,
                             const char *value) {
    size_t prefix_len = strlen(prefix);
    size_t value_len = value ? strlen(value) : 0;
    char *arg = malloc(prefix_len + value_len + 4);
    if (!arg) {
        return false;
    }

    memcpy(arg, "--", 2);
    memcpy(arg + 2, prefix, prefix_len);
    size_t len = prefix_len + 2;
    if (value) {
        arg[len++] = '=';
        memcpy(arg + len, value, value_len);
        len += value_len;
    }
    arg[len] = '\0';
    bool ok = command_buffer_append_argument(buffer, arg);
    free(arg);
    return ok;
}

char *
sc_gui_command_build(const char *executable,
                     const struct sc_gui_command_option *options,
                     size_t count) {
    struct command_buffer buffer = {0};

    if (!command_buffer_append_argument(&buffer, executable)) {
        goto error;
    }

    for (size_t i = 0; i < count; ++i) {
        if (!command_buffer_append_option(&buffer, options[i].name,
                                           options[i].value)) {
            goto error;
        }
    }

    return buffer.data;

error:
    free(buffer.data);
    return NULL;
}
