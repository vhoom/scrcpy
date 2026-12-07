#include "gui_device.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "gui_process.h"
#include "util/str.h"

/**
 * Copy a UTF-8 string into a fixed destination buffer.
 *
 * @param dst Destination buffer.
 * @param dst_size Destination capacity in bytes.
 * @param src Source UTF-8 string.
 */
static void
copy_string(char *dst, size_t dst_size, const char *src) {
    size_t len = strlen(src);
    if (len >= dst_size) {
        len = dst_size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

/**
 * Parse one line emitted by `adb devices -l`.
 *
 * @param list Destination device list.
 * @param line Mutable UTF-8 line without a newline.
 */
static void
parse_device_line(struct sc_gui_device_list *list, char *line) {
    if (list->count >= SC_GUI_DEVICE_MAX) {
        return;
    }

    char *serial = line;
    while (*serial == ' ' || *serial == '\t') {
        ++serial;
    }
    if (!*serial || !strncmp(serial, "List of devices",
                              sizeof("List of devices") - 1)
            || !strncmp(serial, "* daemon", 8)) {
        return;
    }

    char *state = serial;
    while (*state && *state != ' ' && *state != '\t') {
        ++state;
    }
    if (!*state) {
        return;
    }
    *state++ = '\0';
    while (*state == ' ' || *state == '\t') {
        ++state;
    }

    char *state_end = state;
    while (*state_end && *state_end != ' ' && *state_end != '\t') {
        ++state_end;
    }
    *state_end = '\0';
    if (!*state) {
        return;
    }

    struct sc_gui_device *device = &list->devices[list->count++];
    copy_string(device->serial, sizeof(device->serial), serial);
    copy_string(device->state, sizeof(device->state), state);
}

/**
 * Parse the complete adb output into devices.
 *
 * @param output Mutable UTF-8 output buffer.
 * @param list Destination device list.
 */
static void
parse_devices(char *output, struct sc_gui_device_list *list) {
    list->count = 0;
    char *line = output;
    while (line && *line) {
        char *next = strchr(line, '\n');
        if (next) {
            *next = '\0';
        }

        size_t len = strlen(line);
        while (len && line[len - 1] == '\r') {
            line[--len] = '\0';
        }
        parse_device_line(list, line);
        line = next ? next + 1 : NULL;
    }
}

/**
 * Set a fixed-size UTF-8 error message.
 *
 * @param error Destination buffer.
 * @param error_size Destination capacity in bytes.
 * @param message UTF-8 message.
 */
static void
set_error(char *error, size_t error_size, const char *message) {
    if (error_size) {
        copy_string(error, error_size, message);
    }
}

/**
 * Append one diagnostic line to a device result.
 *
 * @param out Device result receiving the text.
 * @param text UTF-8 text to append.
 */
static void
append_diagnostic(struct sc_gui_device_list *out, const char *text) {
    size_t used = strlen(out->diagnostic);
    if (used >= sizeof(out->diagnostic) - 1) {
        return;
    }
    if (used) {
        out->diagnostic[used++] = '\n';
        out->diagnostic[used] = '\0';
    }
    copy_string(out->diagnostic + used, sizeof(out->diagnostic) - used, text);
}

/**
 * Describe a Win32 error in UTF-8.
 *
 * @param buffer Destination buffer.
 * @param buffer_size Destination capacity in bytes.
 * @param error_code Win32 error code.
 */
static void
format_windows_error(char *buffer, size_t buffer_size, DWORD error_code) {
    wchar_t wide[384];
    DWORD length = FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, error_code, 0, wide, ARRAY_LEN(wide), NULL);
    if (length) {
        while (length && (wide[length - 1] == L'\r'
                || wide[length - 1] == L'\n')) {
            wide[--length] = L'\0';
        }
        char *utf8 = sc_str_from_wchars(wide);
        if (utf8) {
            copy_string(buffer, buffer_size, utf8);
            free(utf8);
            return;
        }
    }
    snprintf(buffer, buffer_size, "Windows error %lu", error_code);
}

bool
sc_gui_device_list_refresh(struct sc_gui_device_list *out,
                           char *error, size_t error_size) {
    out->count = 0;
    out->diagnostic[0] = '\0';
    if (error_size) {
        error[0] = '\0';
    }

    wchar_t command[] = L"adb.exe devices -l";
    char *output = NULL;
    DWORD exit_code = 1;
    DWORD error_code = 0;
    if (!sc_gui_process_capture(command, &output, &exit_code, &error_code)) {
        char message[512];
        format_windows_error(message, sizeof(message), error_code);
        append_diagnostic(out, message);
        set_error(error, error_size, "adb.exe devices -l could not be started");
        return false;
    }

    if (output) {
        copy_string(out->diagnostic, sizeof(out->diagnostic), output);
    }
    if (exit_code != 0) {
        char message[64];
        snprintf(message, sizeof(message), "adb exit code: %lu",
                 exit_code);
        append_diagnostic(out, message);
        free(output);
        set_error(error, error_size,
                  "adb.exe devices -l returned a non-zero exit code");
        return false;
    }

    parse_devices(output, out);
    free(output);
    return true;
}
