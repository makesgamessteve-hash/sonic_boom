#ifndef SB_INPUT_H
#define SB_INPUT_H
#include <SDL3/SDL.h>
#include <lua.h>

/* Raw input state, polled by Lua (sb.input.*). Game actions are mapped in scripts/game/input.lua. */
void sb_input_init(SDL_Window *win);
void sb_input_shutdown(void);
void sb_input_event(const SDL_Event *ev);
void sb_input_end_frame(void); /* clears per-frame deltas */
void sb_input_register_api(void);

/* Pushes the Lua table describing ev (or nothing, returning 0, for events scripts don't need). */
int sb_input_push_event(lua_State *L, const SDL_Event *ev);

#endif
