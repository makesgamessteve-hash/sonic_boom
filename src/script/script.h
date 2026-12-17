#ifndef SB_SCRIPT_H
#define SB_SCRIPT_H
#include <stdbool.h>
#include <lua.h>
#include <lauxlib.h>

/* One Lua state for the whole game. Scripts load from the data folder via require(). */
bool sb_script_init(const char *coverage_path);
void sb_script_shutdown(void);
lua_State *sb_script_L(void);

/* Adds funcs to the global table sb.<name> (or sb itself when name is NULL). */
void sb_script_register(const char *name, const luaL_Reg *funcs);

/* Allows require() to find modules in an extra directory (absolute path; trusted CLI input only). */
void sb_script_add_search_dir(const char *dir);

/* lua_pcall with traceback; logs and pops the error. Returns false on error. */
bool sb_script_pcall(int nargs, int nresults);

/* Loads a data-relative Lua file, pushing the chunk. Logs on failure. */
bool sb_script_load(const char *rel);

/* Last error message (empty if none). */
const char *sb_script_last_error(void);

#endif
