#include "gui_process.h"

#include <stdlib.h>
#include <string.h>

#include "gui_text.h"

#define SC_GUI_GUARD_NAME L"SCRCPY_GUI_CHILD"
#define SC_GUI_GUARD_VALUE L"1"
#define SC_GUI_OUTPUT_LINE_MAX 2048

struct reader_context {
    HWND notify_window; // window receiving forwarded output
    HANDLE read_pipe; // child output pipe owned by this thread
    HANDLE process; // duplicated process handle owned by this thread
    uint64_t session_id; // identifier used to reject stale exit messages
};


/**
 * Create inheritable handles for a child process without a console.
 *
 * @param read_pipe Destination for the parent-side output pipe.
 * @param write_pipe Destination for the child-side output pipe.
 * @param null_input Destination for a child-safe standard input handle.
 * @return true when all handles were created.
 */
static bool
create_process_pipes(HANDLE *read_pipe, HANDLE *write_pipe,
                     HANDLE *null_input) {
    *read_pipe = NULL;
    *write_pipe = NULL;
    *null_input = NULL;

    SECURITY_ATTRIBUTES security = {
        .nLength = sizeof(security),
        .lpSecurityDescriptor = NULL,
        .bInheritHandle = TRUE,
    };
    *null_input = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, &security,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (*null_input == INVALID_HANDLE_VALUE) {
        *null_input = NULL;
        return false;
    }
    if (!CreatePipe(read_pipe, write_pipe, &security, 0)) {
        CloseHandle(*null_input);
        *null_input = NULL;
        return false;
    }
    if (!SetHandleInformation(*read_pipe, HANDLE_FLAG_INHERIT, 0)) {
        DWORD error = GetLastError();
        CloseHandle(*write_pipe);
        CloseHandle(*read_pipe);
        CloseHandle(*null_input);
        *write_pipe = NULL;
        *read_pipe = NULL;
        *null_input = NULL;
        SetLastError(error);
        return false;
    }
    return true;
}

/**
 * Convert and forward one UTF-8 log line to the GUI thread.
 *
 * @param context Reader context containing the destination window.
 * @param line UTF-8 line without a newline.
 */
static void
post_utf8_line(struct reader_context *context, const char *line) {
    wchar_t *wide = sc_gui_text_from_utf8(line);
    if (!wide) {
        return;
    }
    if (!PostMessageW(context->notify_window, SC_GUI_WM_LOG, 0,
                      (LPARAM) wide)) {
        free(wide);
    }
}

/**
 * Forward the child output and final exit code to the GUI thread.
 *
 * @param data Reader context allocated by sc_gui_process_start().
 * @return Thread exit code.
 */
static DWORD WINAPI
reader_thread(void *data) {
    struct reader_context *context = data;
    char line[SC_GUI_OUTPUT_LINE_MAX];
    size_t line_len = 0;
    char chunk[512];
    DWORD read;

    while (ReadFile(context->read_pipe, chunk, sizeof(chunk), &read, NULL)
            && read) {
        for (DWORD i = 0; i < read; ++i) {
            char c = chunk[i];
            if (c == '\n') {
                line[line_len] = '\0';
                if (line_len && line[line_len - 1] == '\r') {
                    line[line_len - 1] = '\0';
                }
                post_utf8_line(context, line);
                line_len = 0;
            } else if (line_len + 1 < sizeof(line)) {
                line[line_len++] = c;
            } else {
                line[line_len] = '\0';
                post_utf8_line(context, line);
                line_len = 0;
            }
        }
    }
    if (line_len) {
        line[line_len] = '\0';
        post_utf8_line(context, line);
    }

    WaitForSingleObject(context->process, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(context->process, &exit_code);

    HWND notify_window = context->notify_window;
    uint64_t session_id = context->session_id;
    CloseHandle(context->process);
    CloseHandle(context->read_pipe);
    free(context);
    PostMessageW(notify_window, SC_GUI_WM_PROCESS_EXIT,
                 (WPARAM) session_id, (LPARAM) exit_code);
    return 0;
}

/**
 * Return whether the child-process guard is already present.
 *
 * @return true when the guard variable has a non-empty value.
 */
static bool
has_child_guard(void) {
    return GetEnvironmentVariableW(SC_GUI_GUARD_NAME, NULL, 0) != 0;
}

void
sc_gui_process_init(struct sc_gui_process *process) {
    process->process = NULL;
    process->reader_thread = NULL;
    process->running = false;
    process->current_session_id = 0;
    process->next_session_id = 0;
}

bool
sc_gui_process_start(struct sc_gui_process *process, HWND notify_window,
                     wchar_t *command_line) {
    if (process->running) {
        return false;
    }

    HANDLE read_pipe;
    HANDLE write_pipe;
    HANDLE null_input;
    if (!create_process_pipes(&read_pipe, &write_pipe, &null_input)) {
        return false;
    }

    STARTUPINFOW startup = {
        .cb = sizeof(startup),
        .dwFlags = STARTF_USESTDHANDLES,
        .hStdInput = null_input,
        .hStdOutput = write_pipe,
        .hStdError = write_pipe,
    };
    PROCESS_INFORMATION child = {0};

    bool guard_existed = has_child_guard();
    if (!guard_existed
            && !SetEnvironmentVariableW(SC_GUI_GUARD_NAME,
                                        SC_GUI_GUARD_VALUE)) {
        DWORD error = GetLastError();
        CloseHandle(write_pipe);
        CloseHandle(read_pipe);
        CloseHandle(null_input);
        SetLastError(error);
        return false;
    }
    BOOL created = CreateProcessW(NULL, command_line, NULL, NULL, TRUE,
                                  CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT
                                  | CREATE_NEW_PROCESS_GROUP,
                                  NULL, NULL, &startup, &child);
    DWORD create_error = GetLastError();
    if (!guard_existed) {
        SetEnvironmentVariableW(SC_GUI_GUARD_NAME, NULL);
    }

    CloseHandle(write_pipe);
    CloseHandle(null_input);
    if (!created) {
        CloseHandle(read_pipe);
        SetLastError(create_error);
        return false;
    }
    CloseHandle(child.hThread);

    HANDLE wait_process = NULL;
    if (!DuplicateHandle(GetCurrentProcess(), child.hProcess,
                         GetCurrentProcess(), &wait_process, 0, FALSE,
                         DUPLICATE_SAME_ACCESS)) {
        DWORD error = GetLastError();
        TerminateProcess(child.hProcess, 1);
        CloseHandle(child.hProcess);
        CloseHandle(read_pipe);
        SetLastError(error);
        return false;
    }

    struct reader_context *context = malloc(sizeof(*context));
    if (!context) {
        CloseHandle(wait_process);
        TerminateProcess(child.hProcess, 1);
        CloseHandle(child.hProcess);
        CloseHandle(read_pipe);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return false;
    }

    context->notify_window = notify_window;
    context->read_pipe = read_pipe;
    context->process = wait_process;
    uint64_t session_id = process->next_session_id + 1;
    context->session_id = session_id;
    HANDLE thread = CreateThread(NULL, 0, reader_thread, context, 0, NULL);
    if (!thread) {
        DWORD error = GetLastError();
        free(context);
        CloseHandle(wait_process);
        TerminateProcess(child.hProcess, 1);
        CloseHandle(child.hProcess);
        CloseHandle(read_pipe);
        SetLastError(error);
        return false;
    }

    process->process = child.hProcess;
    process->reader_thread = thread;
    process->current_session_id = session_id;
    process->next_session_id = session_id;
    process->running = true;
    return true;
}

void
sc_gui_process_stop(struct sc_gui_process *process) {
    if (process->process) {
        TerminateProcess(process->process, 1);
        WaitForSingleObject(process->process, 3000);
        CloseHandle(process->process);
        process->process = NULL;
    }
    if (process->reader_thread) {
        WaitForSingleObject(process->reader_thread, 3000);
        CloseHandle(process->reader_thread);
        process->reader_thread = NULL;
    }
    process->running = false;
    process->current_session_id = 0;
}

void
sc_gui_process_release(struct sc_gui_process *process) {
    if (process->process) {
        CloseHandle(process->process);
        process->process = NULL;
    }
    if (process->reader_thread) {
        CloseHandle(process->reader_thread);
        process->reader_thread = NULL;
    }
    process->running = false;
    process->current_session_id = 0;
}

bool
sc_gui_process_capture(wchar_t *command_line, char **output,
                       DWORD *exit_code, DWORD *error_code) {
    *output = NULL;
    *exit_code = 1;
    *error_code = 0;

    HANDLE read_pipe;
    HANDLE write_pipe;
    HANDLE null_input;
    if (!create_process_pipes(&read_pipe, &write_pipe, &null_input)) {
        *error_code = GetLastError();
        return false;
    }

    STARTUPINFOW startup = {
        .cb = sizeof(startup),
        .dwFlags = STARTF_USESTDHANDLES,
        .hStdInput = null_input,
        .hStdOutput = write_pipe,
        .hStdError = write_pipe,
    };
    PROCESS_INFORMATION process = {0};
    BOOL created = CreateProcessW(NULL, command_line, NULL, NULL, TRUE,
                                  CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT,
                                  NULL, NULL, &startup, &process);
    DWORD create_error = GetLastError();
    CloseHandle(write_pipe);
    CloseHandle(null_input);
    if (!created) {
        CloseHandle(read_pipe);
        *error_code = create_error;
        return false;
    }
    CloseHandle(process.hThread);

    size_t capacity = 4096;
    size_t length = 0;
    char *buffer = malloc(capacity);
    if (!buffer) {
        TerminateProcess(process.hProcess, 1);
        CloseHandle(process.hProcess);
        CloseHandle(read_pipe);
        *error_code = ERROR_NOT_ENOUGH_MEMORY;
        return false;
    }

    char chunk[1024];
    DWORD read;
    while (ReadFile(read_pipe, chunk, sizeof(chunk), &read, NULL) && read) {
        if (length + read + 1 > capacity) {
            while (length + read + 1 > capacity) {
                capacity *= 2;
            }
            char *grown = realloc(buffer, capacity);
            if (!grown) {
                free(buffer);
                TerminateProcess(process.hProcess, 1);
                CloseHandle(process.hProcess);
                CloseHandle(read_pipe);
                *error_code = ERROR_NOT_ENOUGH_MEMORY;
                return false;
            }
            buffer = grown;
        }
        memcpy(buffer + length, chunk, read);
        length += read;
    }
    buffer[length] = '\0';

    WaitForSingleObject(process.hProcess, INFINITE);
    if (!GetExitCodeProcess(process.hProcess, exit_code)) {
        *error_code = GetLastError();
        *exit_code = 1;
    }
    CloseHandle(process.hProcess);
    CloseHandle(read_pipe);
    if (*error_code) {
        free(buffer);
        return false;
    }

    *output = buffer;
    return true;
}
