#include "gui_command.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct command_buffer {
    char *data; // UTF-8 command line being accumulated
    size_t len; // bytes currently used
    size_t capacity; // allocated bytes for data
};

/**
 * Ensure a command buffer can hold a number of additional bytes.
 *
 * @param buffer Command buffer to grow.
 * @param extra Number of bytes to append after the current terminator.
 * @return true on success, false on allocation failure.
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
 * Append bytes to a command buffer.
 *
 * @param buffer Command buffer to update.
 * @param data Bytes to append.
 * @param len Number of bytes to append.
 * @return true on success, false on allocation failure.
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
 * Append a quoted Windows command-line argument.
 *
 * @param buffer Command buffer to update.
 * @param arg UTF-8 argument to quote and append.
 * @return true on success, false on allocation failure.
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
 * Append a prefixed option and its value.
 *
 * @param buffer Command buffer to update.
 * @param prefix Option name ending with '='.
 * @param value UTF-8 option value.
 * @return true on success, false on allocation failure.
 */
static bool
command_buffer_append_option(struct command_buffer *buffer, const char *prefix,
                             const char *value) {
    size_t prefix_len = strlen(prefix);
    size_t value_len = strlen(value);
    char *arg = malloc(prefix_len + value_len + 1);
    if (!arg) {
        return false;
    }

    memcpy(arg, prefix, prefix_len);
    memcpy(arg + prefix_len, value, value_len + 1);
    bool ok = command_buffer_append_argument(buffer, arg);
    free(arg);
    return ok;
}

char *
sc_gui_command_build(const char *executable,
                     const struct sc_gui_command_config *config) {
    struct command_buffer buffer = {0};

    if (!command_buffer_append_argument(&buffer, executable)) {
        goto error;
    }

    if (*config->serial
            && !command_buffer_append_option(&buffer, "--serial=",
                                             config->serial)) {
        goto error;
    }

    if (config->camera) {
        if (!command_buffer_append_argument(&buffer, "--video-source=camera")
                || (*config->camera_id
                    && !command_buffer_append_option(&buffer, "--camera-id=",
                                                     config->camera_id))) {
            goto error;
        }
    }

    if (!config->audio
            && !command_buffer_append_argument(&buffer, "--no-audio")) {
        goto error;
    }
    if (!config->control
            && !command_buffer_append_argument(&buffer, "--no-control")) {
        goto error;
    }
    if (config->fullscreen
            && !command_buffer_append_argument(&buffer, "--fullscreen")) {
        goto error;
    }
    if (config->always_on_top
            && !command_buffer_append_argument(&buffer, "--always-on-top")) {
        goto error;
    }

    return buffer.data;

error:
    free(buffer.data);
    return NULL;
}
