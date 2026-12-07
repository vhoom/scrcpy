#include "gui_text.h"

#include <stdlib.h>
#include <windows.h>

wchar_t *
sc_gui_text_from_utf8(const char *text) {
    UINT code_page = CP_UTF8;
    DWORD flags = MB_ERR_INVALID_CHARS;
    int length = MultiByteToWideChar(code_page, flags, text, -1, NULL, 0);
    if (length <= 0) {
        code_page = CP_ACP;
        flags = 0;
        length = MultiByteToWideChar(code_page, flags, text, -1, NULL, 0);
    }
    if (length <= 0) {
        return NULL;
    }

    wchar_t *wide = malloc((size_t) length * sizeof(*wide));
    if (!wide) {
        return NULL;
    }
    if (!MultiByteToWideChar(code_page, flags, text, -1, wide, length)) {
        free(wide);
        return NULL;
    }
    return wide;
}