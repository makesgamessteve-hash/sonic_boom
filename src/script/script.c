#include "script/script.h"
#include "core/vfs.h"
#include <SDL3/SDL.h>
#include <lualib.h>

static lua_State *g_L;
static char *g_cov_path;
static char g_last_error[1024];
static const char COV_KEY[] = "sb.coverage";

static void cov_hook(lua_State *L, lua_Debug *ar) {
    if (ar->event != LUA_HOOKLINE || !lua_getinfo(L, "S", ar) || ar->source[0] != '@') return;
    lua_getfield(L, LUA_REGISTRYINDEX, COV_KEY);
    if (lua_getfield(L, -1, ar->source + 1) != LUA_TTABLE) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setfield(L, -3, ar->source + 1);
    }
    lua_pushboolean(L, 1);
    lua_rawseti(L, -2, ar->currentline);
    lua_pop(L, 2);
}

/* Count events stop a runaway script; line events still feed the coverage hook. */
static void limit_hook(lua_State *L, lua_Debug *ar) {
    if (ar->event == LUA_HOOKCOUNT) luaL_error(L, "instruction limit exceeded (endless loop?)");
    cov_hook(L, ar);
}

/* limit(fn, max_instructions) -> true, results... | false, message: runs fn with a budget, for code
   typed by players (songs) that must not freeze the game. */
static int l_limit(lua_State *L) {
    luaL_checktype(L, 1, LUA_TFUNCTION);
    int budget = (int)luaL_checkinteger(L, 2);
    luaL_argcheck(L, budget > 0, 2, "budget must be positive");
    lua_State *co = lua_newthread(L);
    lua_pushvalue(L, 1);
    lua_xmove(L, co, 1);
    lua_sethook(co, limit_hook, lua_gethookmask(L) | LUA_MASKCOUNT, budget);
    int nres = 0, status = lua_resume(co, L, 0, &nres);
    if (status != LUA_OK) {
        luaL_pushfail(L);
        if (status == LUA_YIELD) lua_pushliteral(L, "cannot yield inside a limited call");
        else lua_xmove(co, L, 1);
        return 2;
    }
    lua_pushboolean(L, 1);
    lua_xmove(co, L, nres);
    return nres + 1;
}

/* Writes lcov. Lines are emitted unsorted; lcov consumers do not require order. */
static void cov_write(lua_State *L) {
    SDL_IOStream *io = SDL_IOFromFile(g_cov_path, "w");
    if (!io) { SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "cannot write %s", g_cov_path); return; }
    lua_getfield(L, LUA_REGISTRYINDEX, COV_KEY);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        SDL_IOprintf(io, "SF:%s\n", lua_tostring(L, -2));
        lua_pushnil(L);
        while (lua_next(L, -2)) {
            SDL_IOprintf(io, "DA:%d,1\n", (int)lua_tointeger(L, -2));
            lua_pop(L, 1);
        }
        SDL_IOprintf(io, "end_of_record\n");
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    SDL_CloseIO(io);
}

static int traceback(lua_State *L) {
    luaL_traceback(L, L, lua_tostring(L, 1), 1);
    return 1;
}

bool sb_script_pcall(int nargs, int nresults) {
    lua_State *L = g_L;
    int base = lua_gettop(L) - nargs;
    lua_pushcfunction(L, traceback);
    lua_insert(L, base);
    int rc = lua_pcall(L, nargs, nresults, base);
    lua_remove(L, base);
    if (rc != LUA_OK) {
        SDL_strlcpy(g_last_error, lua_tostring(L, -1), sizeof g_last_error);
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "lua: %s", g_last_error);
        lua_pop(L, 1);
        return false;
    }
    return true;
}

const char *sb_script_last_error(void) { return g_last_error; }

static bool load_buffer(lua_State *L, const char *rel) {
    size_t len;
    char *src = sb_vfs_read(rel, &len);
    if (!src) {
        lua_pushfstring(L, "cannot read %s", rel);
        return false;
    }
    char chunk[512];
    SDL_snprintf(chunk, sizeof chunk, "@%s", rel);
    int rc = luaL_loadbufferx(L, src, len, chunk, "t");
    SDL_free(src);
    return rc == LUA_OK;
}

bool sb_script_load(const char *rel) {
    if (load_buffer(g_L, rel)) return true;
    SDL_strlcpy(g_last_error, lua_tostring(g_L, -1), sizeof g_last_error);
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "lua: %s", g_last_error);
    lua_pop(g_L, 1);
    return false;
}

/* package.searchers entry: module "a.b" -> data/scripts/a/b.lua */
static int data_searcher(lua_State *L) {
    const char *name = luaL_checkstring(L, 1);
    luaL_Buffer b;
    luaL_buffinit(L, &b);
    luaL_addstring(&b, "scripts/");
    for (const char *p = name; *p; p++) luaL_addchar(&b, *p == '.' ? '/' : *p);
    luaL_addstring(&b, ".lua");
    luaL_pushresult(&b);
    const char *rel = lua_tostring(L, -1);
    if (sb_vfs_mtime(rel) < 0) {
        lua_pushfstring(L, "no file '%s' in data folder", rel);
        return 1;
    }
    if (!load_buffer(L, rel)) return lua_error(L);
    lua_pushvalue(L, -2); /* second loader argument: the file name */
    return 2;
}

void sb_script_add_search_dir(const char *dir) {
    lua_State *L = g_L;
    lua_getglobal(L, "package");
    lua_getfield(L, -1, "path");
    lua_pushfstring(L, "%s;%s/?.lua", lua_tostring(L, -1), dir);
    lua_setfield(L, -3, "path");
    lua_pop(L, 2);
}

void sb_script_register(const char *name, const luaL_Reg *funcs) {
    lua_State *L = g_L;
    lua_getglobal(L, "sb");
    if (name) {
        if (lua_getfield(L, -1, name) != LUA_TTABLE) {
            lua_pop(L, 1);
            lua_newtable(L);
            lua_pushvalue(L, -1);
            lua_setfield(L, -3, name);
        }
    }
    luaL_setfuncs(L, funcs, 0);
    lua_pop(L, name ? 2 : 1);
}

static void sandbox(lua_State *L) {
    static const char *const remove_globals[] = { "dofile", "loadfile", "io", NULL };
    for (int i = 0; remove_globals[i]; i++) {
        lua_pushnil(L);
        lua_setglobal(L, remove_globals[i]);
    }
    static const char *const remove_os[] = { "execute", "exit", "remove", "rename", "tmpname", "getenv", NULL };
    lua_getglobal(L, "os");
    for (int i = 0; remove_os[i]; i++) {
        lua_pushnil(L);
        lua_setfield(L, -2, remove_os[i]);
    }
    lua_pop(L, 1);
    /* searchers: keep preload (1), replace file searchers with the data searcher, keep path searcher for tests */
    lua_getglobal(L, "package");
    lua_pushliteral(L, "");
    lua_setfield(L, -2, "path");
    lua_pushliteral(L, "");
    lua_setfield(L, -2, "cpath");
    lua_getfield(L, -1, "searchers");
    lua_pushnil(L);
    lua_rawseti(L, -2, 4);
    lua_pushnil(L);
    lua_rawseti(L, -2, 3);
    lua_rawgeti(L, -1, 2);        /* Lua path searcher */
    lua_rawseti(L, -2, 3);
    lua_pushcfunction(L, data_searcher);
    lua_rawseti(L, -2, 2);
    lua_pop(L, 2);
}

bool sb_script_init(const char *coverage_path) {
    g_L = luaL_newstate();
    if (!g_L) return false;
    g_last_error[0] = 0;
    luaL_openlibs(g_L);
    sandbox(g_L);
    lua_newtable(g_L);
    lua_pushcfunction(g_L, l_limit);
    lua_setfield(g_L, -2, "limit");
    lua_setglobal(g_L, "sb");
    if (coverage_path) {
        g_cov_path = SDL_strdup(coverage_path);
        lua_newtable(g_L);
        lua_setfield(g_L, LUA_REGISTRYINDEX, COV_KEY);
        lua_sethook(g_L, cov_hook, LUA_MASKLINE, 0);
    }
    return true;
}

lua_State *sb_script_L(void) { return g_L; }

void sb_script_shutdown(void) {
    if (!g_L) return;
    if (g_cov_path) cov_write(g_L);
    SDL_free(g_cov_path);
    g_cov_path = NULL;
    lua_close(g_L);
    g_L = NULL;
}
