#include "core/web.h"
#include "core/vfs.h"
#include "script/script.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
/* The JavaScript halves live in web/pre.js (Module.sbWeb). */
EM_JS(void, js_persist, (void), { Module.sbWeb.persist(); });
EM_JS(int, js_download, (const char *path, const char *name), {
    return Module.sbWeb.download(UTF8ToString(path), UTF8ToString(name)) ? 1 : 0;
});
EM_JS(int, js_export_song, (const char *name, const char *data, const char *user), {
    return Module.sbWeb.exportSong(UTF8ToString(name), UTF8ToString(data), UTF8ToString(user)) ? 1 : 0;
});
EM_JS(void, js_import_song, (const char *user), { Module.sbWeb.importSong(UTF8ToString(user)); });
EM_JS(char *, js_take, (int which), {
    const s = Module.sbWeb.take(which);
    return s === null ? 0 : stringToNewUTF8(s);
});
EM_JS(void, js_keyboard, (int on), { Module.sbWeb.keyboard(!!on); });
EM_JS(int, js_touch_screen, (void), { return matchMedia('(pointer: coarse)').matches ? 1 : 0; });

void sb_web_persist(void) { js_persist(); }
bool sb_web_download(const char *path, const char *name) { return js_download(path, name); }

static int l_export_song(lua_State *L) {
    const char *name = luaL_checkstring(L, 1);
    luaL_argcheck(L, sb_vfs_is_safe(name) && !SDL_strchr(name, '/'), 1, "bad song name");
    const char *user = sb_vfs_user_root();
    lua_pushboolean(L, js_export_song(name, sb_vfs_root(), user ? user : ""));
    return 1;
}
static int l_import_song(lua_State *L) {
    const char *user = sb_vfs_user_root();
    if (user) js_import_song(user);
    lua_pushboolean(L, user != NULL);
    return 1;
}
static int take(lua_State *L, int which) {
    char *s = js_take(which);
    if (s) lua_pushstring(L, s);
    else lua_pushnil(L);
    free(s);
    return 1;
}
static int l_imported(lua_State *L) { return take(L, 0); }
static int l_typed(lua_State *L) { return take(L, 1); }
static int l_keyboard(lua_State *L) { js_keyboard(lua_toboolean(L, 1)); return 0; }
#define SB_WEB 1
#else
void sb_web_persist(void) {}
bool sb_web_download(const char *path, const char *name) { (void)path; (void)name; return false; }

static int l_no(lua_State *L) { lua_pushboolean(L, 0); return 1; }
static int l_nil(lua_State *L) { lua_pushnil(L); return 1; }
#define l_export_song l_no
#define l_import_song l_no
#define l_imported l_nil
#define l_typed l_nil
#define l_keyboard l_nil
#define js_touch_screen() 0
#define SB_WEB 0
#endif

/* sb.web: available, touch_screen, export_song(name), import_song(), imported(), typed(), keyboard(on) */
void sb_web_register_api(void) {
    static const luaL_Reg funcs[] = {
        { "export_song", l_export_song }, { "import_song", l_import_song }, { "imported", l_imported },
        { "typed", l_typed }, { "keyboard", l_keyboard }, { NULL, NULL },
    };
    sb_script_register("web", funcs);
    lua_State *L = sb_script_L();
    lua_getglobal(L, "sb");
    lua_getfield(L, -1, "web");
    lua_pushboolean(L, SB_WEB);
    lua_setfield(L, -2, "available");
    lua_pushboolean(L, js_touch_screen());
    lua_setfield(L, -2, "touch_screen");
    lua_pop(L, 2);
}
