#ifndef SC_GUI_COMMAND_H
#define SC_GUI_COMMAND_H

#include "common.h"

#include <stdbool.h>

/**
 * Describes the user-selectable options used to start a scrcpy session.
 */
struct sc_gui_command_config {
    const char *serial; // UTF-8 device serial, or an empty string
    bool camera; // true to capture a camera, false to mirror the display
    const char *camera_id; // UTF-8 camera identifier, or an empty string
    bool audio; // true to enable audio playback
    bool control; // true to enable keyboard and mouse control
    bool fullscreen; // true to start the video window fullscreen
    bool always_on_top; // true to keep the video window above other windows
};

/**
 * Build a Windows command line for a scrcpy child process.
 *
 * @param executable UTF-8 path to the executable to launch.
 * @param config User-selected command options.
 * @return Newly allocated UTF-8 command line, or NULL on allocation failure.
 */
char *
sc_gui_command_build(const char *executable,
                     const struct sc_gui_command_config *config);

#endif
