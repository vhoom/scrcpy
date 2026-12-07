#ifndef SC_GUI_FILE_LOG_H
#define SC_GUI_FILE_LOG_H

#include "common.h"

#include <stdbool.h>
#include <windows.h>

/**
 * Owns a writable UTF-8 text log used by the GUI.
 */
struct sc_gui_file_log {
    HANDLE file; // append-only log file handle
    CRITICAL_SECTION mutex; // serializes writes from GUI threads
    wchar_t path[32768]; // resolved log file path
    bool initialized; // true once the critical section is ready
};

/**
 * Create a timestamped .log file beside the executable or in the temp folder.
 *
 * @param log Log owner to initialize.
 * @return true when a log file was opened for appending.
 */
bool
sc_gui_file_log_init(struct sc_gui_file_log *log);

/**
 * Append one timestamped text record.
 *
 * @param log Initialized log owner.
 * @param text UTF-16 text without a trailing newline requirement.
 */
void
sc_gui_file_log_write(struct sc_gui_file_log *log, const wchar_t *text);

/**
 * Flush and close the log file.
 *
 * @param log Log owner to close.
 */
void
sc_gui_file_log_close(struct sc_gui_file_log *log);

#endif
