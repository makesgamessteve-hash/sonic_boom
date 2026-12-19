/* sb.* functions that only need the core: logging, data files, platform info. */
#include "script/script.h"
#include "core/vfs.h"
#include <SDL3/SDL.h>

static int l_log(lua_State *L) {
    int n = lua_gettop(L);
    luaL_Buffer b;
    luaL_buffinit(L, &b);
    for (int i = 1; i <= n; i++) {
        if (i > 1) luaL_addchar(&b, ' ');
        luaL_tolstring(L, i, NULL);
        luaL_addvalue(&b);
    }
    luaL_pushresult(&b);
    SDL_Log("%s", lua_tostring(L, -1));
    return 0;
}

static int l_read(lua_State *L) {
    const char *rel = luaL_checkstring(L, 1);
    size_t len;
    char *data = sb_vfs_read(rel, &len);
    if (!data) {
        luaL_pushfail(L);
        lua_pushfstring(L, "cannot read %s", rel);
        return 2;
    }
    lua_pushlstring(L, data, len);
    SDL_free(data);
    return 1;
}

static int l_exists(lua_State *L) {
    lua_pushboolean(L, sb_vfs_mtime(luaL_checkstring(L, 1)) >= 0);
    return 1;
}

static int l_mtime(lua_State *L) {
    lua_pushinteger(L, (lua_Integer)sb_vfs_mtime(luaL_checkstring(L, 1)));
    return 1;
}

/* write(path, text) -> true | fail, message: saves to the user folder (the data folder is never changed) */
static int l_write(lua_State *L) {
    size_t len;
    const char *rel = luaL_checkstring(L, 1), *data = luaL_checklstring(L, 2, &len);
    if (sb_vfs_write(rel, data, len)) {
        lua_pushboolean(L, 1);
        return 1;
    }
    luaL_pushfail(L);
    lua_pushfstring(L, "cannot write %s", rel);
    return 2;
}

/* remove(path) -> bool: deletes the user copy, so the original data file shows again */
static int l_remove(lua_State *L) {
    lua_pushboolean(L, sb_vfs_remove(luaL_checkstring(L, 1)));
    return 1;
}

/* modified(path) -> bool: a user copy shadows the data file */
static int l_modified(lua_State *L) {
    lua_pushboolean(L, sb_vfs_is_user(luaL_checkstring(L, 1)));
    return 1;
}

static void add_name(const char *name, void *ud) {
    lua_State *L = ud;
    lua_pushboolean(L, 1);
    lua_setfield(L, -2, name);
}

/* list(folder) -> sorted names of the entries in the data and user folders */
static int l_list(lua_State *L) {
    const char *rel = luaL_checkstring(L, 1);
    lua_newtable(L);
    sb_vfs_list(rel, add_name, L);
    lua_newtable(L);
    int n = 0;
    lua_pushnil(L);
    while (lua_next(L, -3)) {
        lua_pop(L, 1);
        lua_pushvalue(L, -1);
        lua_rawseti(L, -3, ++n);
    }
    lua_getglobal(L, "table");
    lua_getfield(L, -1, "sort");
    lua_pushvalue(L, -3);
    lua_call(L, 1, 0);
    lua_pop(L, 1);
    return 1;
}

static int l_platform(lua_State *L) {
    lua_pushstring(L, SDL_GetPlatform());
    return 1;
}

static int l_time(lua_State *L) {
    lua_pushnumber(L, (lua_Number)SDL_GetTicksNS() / 1e9);
    return 1;
}

void sb_api_core_register(void) {
    static const luaL_Reg funcs[] = {
        { "log", l_log },
        { "read", l_read },
        { "exists", l_exists },
        { "mtime", l_mtime },
        { "write", l_write },
        { "remove", l_remove },
        { "modified", l_modified },
        { "list", l_list },
        { "platform", l_platform },
        { "time", l_time },
        { NULL, NULL },
    };
    sb_script_register(NULL, funcs);
    lua_State *L = sb_script_L();
    lua_getglobal(L, "sb");
    lua_pushliteral(L, SB_VERSION);
    lua_setfield(L, -2, "version");
    lua_pop(L, 1);
}
