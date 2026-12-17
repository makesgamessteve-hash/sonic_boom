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
        { "platform", l_platform },
        { "time", l_time },
        { NULL, NULL },
    };
    sb_script_register(NULL, funcs);
    lua_State *L = sb_script_L();
    lua_getglobal(L, "sb");
    lua_pushliteral(L, "0.1.0");
    lua_setfield(L, -2, "version");
    lua_pop(L, 1);
}
