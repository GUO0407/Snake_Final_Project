#include "desktop_input.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <imm.h>
#endif

void DisableWindowIme(void *window)
{
#ifdef _WIN32
    /* The game uses keys and digit fields, so this window needs no IME context. */
    ImmAssociateContext((HWND)window, NULL);
#else
    (void)window;
#endif
}
