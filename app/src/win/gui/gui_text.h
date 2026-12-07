#ifndef SC_GUI_TEXT_H
#define SC_GUI_TEXT_H

#include "common.h"

/**
 * Convert UTF-8 text to a new UTF-16 string.
 *
 * Invalid UTF-8 falls back to the active Windows ANSI code page.
 *
 * @param text Null-terminated source text.
 * @return Newly allocated UTF-16 text, or NULL on conversion or allocation
 * failure.
 */
wchar_t *
sc_gui_text_from_utf8(const char *text);

#endif