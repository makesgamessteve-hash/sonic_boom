#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>
#include "app.h"

SDL_AppResult SDL_AppInit(void **state, int argc, char **argv) { return sb_app_init(argc, argv); }
SDL_AppResult SDL_AppIterate(void *state) { return sb_app_iterate(); }
SDL_AppResult SDL_AppEvent(void *state, SDL_Event *ev) { return sb_app_event(ev); }
void SDL_AppQuit(void *state, SDL_AppResult result) { sb_app_quit(result); }
