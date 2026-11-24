#include "app.h"

#include <stdlib.h>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

int main(void)
{
    App *app = calloc(1, sizeof *app);
    if (!app) return EXIT_FAILURE;
    if (!AppInit(app)) {
        free(app);
        return EXIT_FAILURE;
    }
#ifdef __EMSCRIPTEN__
    /* The browser schedules frames and retains this context between callbacks. */
    emscripten_set_main_loop_arg(AppFrame, app, 0, true);
#else
    while (!app->exit_requested && !WindowShouldClose()) AppFrame(app);
    AppDestroy(app);
    free(app);
#endif
    return EXIT_SUCCESS;
}
