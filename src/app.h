#ifndef SB_APP_H
#define SB_APP_H
#include <SDL3/SDL.h>

/* The game loop, driven by SDL's main callbacks (see main.c). */
SDL_AppResult sb_app_init(int argc, char **argv);
SDL_AppResult sb_app_iterate(void);
SDL_AppResult sb_app_event(SDL_Event *ev);
void sb_app_quit(SDL_AppResult result);

#endif
