#ifndef SC_GUI_DEVICE_H
#define SC_GUI_DEVICE_H

#include "common.h"

#include <stdbool.h>
#include <stddef.h>

#define SC_GUI_DEVICE_SERIAL_MAX 256
#define SC_GUI_DEVICE_STATE_MAX 32
#define SC_GUI_DEVICE_MAX 32
#define SC_GUI_DEVICE_DIAGNOSTIC_MAX 16384

/**
 * Describes one adb device row.
 */
struct sc_gui_device {
    char serial[SC_GUI_DEVICE_SERIAL_MAX]; // UTF-8 adb serial
    char state[SC_GUI_DEVICE_STATE_MAX]; // UTF-8 adb state such as device
};

/**
 * Describes the result of one adb device query.
 */
struct sc_gui_device_list {
    struct sc_gui_device devices[SC_GUI_DEVICE_MAX]; // available rows
    size_t count; // number of initialized rows
    char diagnostic[SC_GUI_DEVICE_DIAGNOSTIC_MAX]; // captured query output
};

/**
 * Query devices through the adb executable available to the process.
 *
 * @param out Destination list replacing its current contents.
 * @param error Destination buffer for a readable UTF-8 error.
 * @param error_size Size of error in bytes.
 * @return true when adb ran, false when invocation or allocation failed.
 */
bool
sc_gui_device_list_refresh(struct sc_gui_device_list *out,
                           char *error, size_t error_size);

#endif
