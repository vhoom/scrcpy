#ifndef SC_GUI_TOOLTIP_H
#define SC_GUI_TOOLTIP_H

#include "common.h"

#include <stdbool.h>
#include <windows.h>

/**
 * Owns the native tooltip window shared by one GUI form.
 */
struct sc_gui_tooltip {
    HWND window; // tooltip window owned by the GUI
};

/**
 * Create a tooltip window for one GUI form.
 *
 * @param tooltip Tooltip owner receiving the native window.
 * @param owner Window owning every control described by the tooltip.
 * @param dpi DPI used to scale tooltip text width.
 * @return true when the tooltip window was created.
 */
bool
sc_gui_tooltip_init(struct sc_gui_tooltip *tooltip, HWND owner, UINT dpi);

/**
 * Update the tooltip layout scale after a window DPI change.
 *
 * @param tooltip Tooltip owner to update.
 * @param dpi New window DPI.
 */
void
sc_gui_tooltip_set_dpi(struct sc_gui_tooltip *tooltip, UINT dpi);

/**
 * Attach one persistent description to a child control.
 *
 * @param tooltip Tooltip owner containing the native window.
 * @param control Child control shown to the user.
 * @param text Description whose storage must outlive the control.
 * @return true when the tool was attached.
 */
bool
sc_gui_tooltip_attach(struct sc_gui_tooltip *tooltip, HWND control,
                      const wchar_t *text);

/**
 * Destroy the native tooltip window.
 *
 * @param tooltip Tooltip owner to release.
 */
void
sc_gui_tooltip_destroy(struct sc_gui_tooltip *tooltip);

#endif
