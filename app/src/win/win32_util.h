#ifndef SC_WIN32_UTIL_H
#define SC_WIN32_UTIL_H

#include "common.h"

#include <windows.h>

#ifndef WM_DPICHANGED
# define WM_DPICHANGED 0x02E0
#endif

/**
 * Return a window DPI while supporting systems without GetDpiForWindow().
 *
 * @param window Window providing the DPI.
 * @return Effective DPI, or 96 when unavailable.
 */
UINT
sc_win32_get_dpi(HWND window);

/**
 * Scale a logical pixel value for a DPI.
 *
 * @param value Logical pixel value at 96 DPI.
 * @param dpi Target DPI.
 * @return DPI-scaled pixel value.
 */
int
sc_win32_scale(int value, UINT dpi);

/**
 * Return a system metric adjusted for a DPI.
 *
 * @param metric System metric identifier.
 * @param dpi Target DPI.
 * @return Metric value in physical pixels.
 */
int
sc_win32_get_metric_for_dpi(int metric, UINT dpi);

#endif