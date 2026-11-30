#include "desktop_input.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <imm.h>
#include <dwmapi.h>
#endif

/* [Self-authored] Keep Windows text composition out of the game window so controls work with an IME active. */
void DisableWindowIme(void *window)
{
#ifdef _WIN32
    /* The game uses keys and digit fields, so this window needs no IME context. */
    ImmAssociateContext((HWND)window, NULL);
#else
    (void)window;
#endif
}

/* The optional DWM styling changes the frame around the game, without affecting the canvas. */
/* [Use of AI] Codex helped add the styled Win32 caption, border, and rounded corners. */
void StyleGameWindow(void *window)
{
#ifdef _WIN32
    HWND handle = (HWND)window;
    const BOOL dark = TRUE;
    const COLORREF title = RGB(15, 28, 35), border = RGB(65, 101, 111), text = RGB(226, 245, 237);
    const DWM_WINDOW_CORNER_PREFERENCE corners = DWMWCP_ROUND;
    DwmSetWindowAttribute(handle, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof dark);
    DwmSetWindowAttribute(handle, DWMWA_CAPTION_COLOR, &title, sizeof title);
    DwmSetWindowAttribute(handle, DWMWA_BORDER_COLOR, &border, sizeof border);
    DwmSetWindowAttribute(handle, DWMWA_TEXT_COLOR, &text, sizeof text);
    DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof corners);
#else
    (void)window;
#endif
}
