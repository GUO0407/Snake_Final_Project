#ifndef DESKTOP_INPUT_H
#define DESKTOP_INPUT_H

/* Pass the native window handle from Raylib. Other platforms use no-op implementations. */
/* [Self-authored] The native input hook keeps the game window on direct key input. */
void DisableWindowIme(void *window);
/* [Use of AI] The native styling hook belongs to the later window finish update. */
void StyleGameWindow(void *window);

#endif
