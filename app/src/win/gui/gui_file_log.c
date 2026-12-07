#include "gui_file_log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>

#include "util/str.h"

/**
 * Extract the directory containing an executable.
 *
 * @param module Buffer receiving the executable path before truncation.
 * @param size Module capacity in wide characters.
 * @return true when a directory separator was found.
 */
static bool
get_module_directory(wchar_t *module, size_t size) {
    DWORD len = GetModuleFileNameW(NULL, module, (DWORD) size);
    if (!len || len >= size) {
        return false;
    }
    while (len && module[len - 1] != L'\\' && module[len - 1] != L'/') {
        --len;
    }
    if (!len) {
        return false;
    }
    module[len] = L'\\';
    module[len + 1] = L'\0';
    return true;
}

/**
 * Create a timestamped log path in one directory.
 *
 * @param directory Directory ending with a path separator.
 * @param path Destination path.
 * @param path_size Destination capacity in wide characters.
 */
static void
build_log_path(const wchar_t *directory, wchar_t *path, size_t path_size) {
    SYSTEMTIME now;
    GetLocalTime(&now);
    _snwprintf(path, path_size,
               L"%lsscrcpy-%04u%02u%02u-%02u%02u%02u-%lu.log",
               directory, now.wYear, now.wMonth, now.wDay, now.wHour,
               now.wMinute, now.wSecond, GetCurrentProcessId());
}

/**
 * Open a path for UTF-8 text append.
 *
 * @param path File path to open.
 * @return Append-capable file handle, or INVALID_HANDLE_VALUE.
 */
static HANDLE
open_log_file(const wchar_t *path) {
    return CreateFileW(path, FILE_APPEND_DATA,
                       FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                       NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

bool
sc_gui_file_log_init(struct sc_gui_file_log *log) {
    memset(log, 0, sizeof(*log));
    log->file = INVALID_HANDLE_VALUE;

    wchar_t directory[32768];
    if (get_module_directory(directory, sizeof(directory)
                                        / sizeof(directory[0]))) {
        build_log_path(directory, log->path,
                       sizeof(log->path) / sizeof(log->path[0]));
        log->file = open_log_file(log->path);
    }

    if (log->file == INVALID_HANDLE_VALUE) {
        DWORD len = GetTempPathW(sizeof(directory) / sizeof(directory[0]),
                                 directory);
        if (len && len < sizeof(directory) / sizeof(directory[0])) {
            build_log_path(directory, log->path,
                           sizeof(log->path) / sizeof(log->path[0]));
            log->file = open_log_file(log->path);
        }
    }

    InitializeCriticalSection(&log->mutex);
    log->initialized = true;
    if (log->file == INVALID_HANDLE_VALUE) {
        log->path[0] = L'\0';
        return false;
    }
    return true;
}

void
sc_gui_file_log_write(struct sc_gui_file_log *log, const wchar_t *text) {
    if (!log->initialized || log->file == INVALID_HANDLE_VALUE) {
        return;
    }

    char *utf8 = sc_str_from_wchars(text);
    if (!utf8) {
        return;
    }

    SYSTEMTIME now;
    GetLocalTime(&now);
    char header[64];
    int header_len = snprintf(header, sizeof(header),
                              "%04u-%02u-%02u %02u:%02u:%02u.%03u ",
                              now.wYear, now.wMonth, now.wDay, now.wHour,
                              now.wMinute, now.wSecond, now.wMilliseconds);
    if (header_len < 0) {
        free(utf8);
        return;
    }

    EnterCriticalSection(&log->mutex);
    DWORD written;
    WriteFile(log->file, header, (DWORD) header_len, &written, NULL);
    WriteFile(log->file, utf8, (DWORD) strlen(utf8), &written, NULL);
    WriteFile(log->file, "\r\n", 2, &written, NULL);
    FlushFileBuffers(log->file);
    LeaveCriticalSection(&log->mutex);
    free(utf8);
}

void
sc_gui_file_log_close(struct sc_gui_file_log *log) {
    if (log->file != INVALID_HANDLE_VALUE) {
        FlushFileBuffers(log->file);
        CloseHandle(log->file);
        log->file = INVALID_HANDLE_VALUE;
    }
    if (log->initialized) {
        DeleteCriticalSection(&log->mutex);
        log->initialized = false;
    }
}
