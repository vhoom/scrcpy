#ifndef SC_GUI_PROCESS_H
#define SC_GUI_PROCESS_H

#include "common.h"

#include <stdbool.h>
#include <stdint.h>
#include <windows.h>

#define SC_GUI_WM_LOG (WM_APP + 1)
#define SC_GUI_WM_PROCESS_EXIT (WM_APP + 2) // wparam: session id; lparam: exit code

/**
 * Owns one scrcpy child process and its redirected output pipe.
 */
struct sc_gui_process {
    HANDLE process; // primary process handle owned by the GUI
    HANDLE reader_thread; // thread forwarding output to the GUI
    bool running; // true while the GUI owns an active child
    uint64_t current_session_id; // identifier carried by the active process
    uint64_t next_session_id; // monotonic identifier source for restarts
};

/**
 * Run a child process and capture its combined standard output and error.
 *
 * @param command_line Mutable complete Windows command line.
 * @param output Destination receiving the newly allocated UTF-8 output.
 * @param exit_code Destination receiving the child exit code.
 * @param error_code Destination receiving a Win32 error code on failure.
 * @return true when the process ran and its output was captured.
 */
bool
sc_gui_process_capture(wchar_t *command_line, char **output,
                       DWORD *exit_code, DWORD *error_code);

/**
 * Initialize an empty process owner.
 *
 * @param process Process owner to initialize.
 */
void
sc_gui_process_init(struct sc_gui_process *process);

/**
 * Start a child executable and redirect its standard output and error.
 *
 * @param process Process owner receiving the handles.
 * @param notify_window Window receiving WM_APP messages.
 * @param command_line Mutable complete Windows command line.
 * @return true when the process and reader thread started.
 */
bool
sc_gui_process_start(struct sc_gui_process *process, HWND notify_window,
                     wchar_t *command_line);

/**
 * Terminate an active child process and close its primary handle.
 *
 * @param process Process owner to stop.
 */
void
sc_gui_process_stop(struct sc_gui_process *process);

/**
 * Close the primary handle after a child has exited naturally.
 *
 * @param process Process owner to release.
 */
void
sc_gui_process_release(struct sc_gui_process *process);

#endif
