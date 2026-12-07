#ifndef SC_TITLEBAR_H
#define SC_TITLEBAR_H

#include "common.h"

#include <stdbool.h>
#include <windows.h>
#include <commctrl.h>
#include <SDL3/SDL_video.h>

struct sc_screen;

/**
 * Stores Win32 non-client state for one SDL video window.
 */
struct sc_screen_titlebar {
    bool active; // true after successful initialization
    HWND window; // subclassed native window
    WNDPROC old_proc; // original SDL window procedure
    struct sc_screen *screen; // owner used to dispatch video actions
    HWND tooltip; // manually tracked tooltip window
    TOOLINFOW tool_info; // reusable tooltip descriptor
    HFONT font; // DPI-scaled title-bar action font
    wchar_t tooltip_text[160]; // backing storage referenced by the tooltip
    int hover; // hovered button index, or -1
    int pressed; // pressed button index, or -1
    bool tracking_leave; // true after non-client mouse tracking starts
};

/**
 * Attach the title-bar action bar to an SDL video window.
 *
 * @param titlebar State attached to the screen.
 * @param screen Screen owning the native window.
 * @param window SDL window whose Win32 handle is subclassed.
 * @return true when every native resource was initialized.
 */
bool
sc_screen_titlebar_init(struct sc_screen_titlebar *titlebar,
                        struct sc_screen *screen, SDL_Window *window);

/**
 * Restore the native window procedure and release title-bar resources.
 *
 * @param titlebar State attached to the screen.
 */
void
sc_screen_titlebar_destroy(struct sc_screen_titlebar *titlebar);

#endif
