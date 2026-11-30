#ifndef DESKTOP_INPUT_H
#define DESKTOP_INPUT_H

/* Pass the native window handle from Raylib. Other platforms use no-op implementations. */
void DisableWindowIme(void *window);
void StyleGameWindow(void *window);

#endif
