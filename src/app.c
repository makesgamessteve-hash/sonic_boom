#include "app.h"
#include "audio/audio.h"
#include "core/args.h"
#include "core/vfs.h"
#include "core/web.h"
#include "xr/xr.h"
#include "input/input.h"
#include "render/gl.h"
#include "render/renderer.h"
#include "script/script.h"

void sb_api_core_register(void);

static struct {
    sb_args args;
    SDL_Window *win;
    SDL_GLContext gl;
    int main_ref;            /* registry ref to the table returned by scripts/main.lua */
    lua_State *test;         /* coroutine running --run script, or NULL */
    int test_ref;
    int frame;
    Uint64 last_ns;
    SDL_AppResult result;    /* SDL_APP_CONTINUE until something asks to stop */
} app;

static int l_quit(lua_State *L) {
    app.result = luaL_optinteger(L, 1, 0) == 0 ? SDL_APP_SUCCESS : SDL_APP_FAILURE;
    return 0;
}

static int l_headless(lua_State *L) {
    lua_pushboolean(L, app.args.headless);
    return 1;
}

static int l_frame(lua_State *L) {
    lua_pushinteger(L, app.frame);
    return 1;
}

static int l_read_pixel(lua_State *L) {
    int x = (int)luaL_checkinteger(L, 1), y = (int)luaL_checkinteger(L, 2);
    unsigned char px[4] = { 0 };
    int w, h;
    SDL_GetWindowSizeInPixels(app.win, &w, &h);
    glReadPixels(x, h - 1 - y, 1, 1, /* top-left origin, like mouse coordinates */ GL_RGBA, GL_UNSIGNED_BYTE, px);
    for (int i = 0; i < 4; i++) lua_pushinteger(L, px[i]);
    return 4;
}

static void register_api(void) {
    sb_api_core_register();
    static const luaL_Reg core[] = {
        { "quit", l_quit }, { "headless", l_headless }, { "frame", l_frame }, { NULL, NULL },
    };
    sb_script_register(NULL, core);
    sb_renderer_register_api();
    static const luaL_Reg gfx[] = { { "read_pixel", l_read_pixel }, { NULL, NULL } };
    sb_script_register("gfx", gfx);
    if (app.args.run_script) sb_renderer_register_test_api();
    sb_input_register_api();
    sb_audio_register_api();
    sb_web_register_api();
    sb_xr_register_api();
    if (app.args.run_script) sb_xr_register_test_api();
}

/* Calls main[name](args...) if it exists. Script errors are logged, never fatal. */
static bool call_main(const char *name, int nargs) {
    lua_State *L = sb_script_L();
    lua_rawgeti(L, LUA_REGISTRYINDEX, app.main_ref);
    if (lua_istable(L, -1)) lua_getfield(L, -1, name);
    else lua_pushnil(L);
    lua_remove(L, -2);
    if (!lua_isfunction(L, -1)) {
        lua_pop(L, 1 + nargs);
        return true;
    }
    lua_insert(L, -1 - nargs);
    return sb_script_pcall(nargs, 0);
}

static bool start_test(const char *path) {
    lua_State *L = sb_script_L();
    const char *slash = SDL_strrchr(path, '/');
    if (slash) {
        char *dirs = NULL;  /* the test's folder, plus ../lib for shared test helpers */
        SDL_asprintf(&dirs, "%.*s/?.lua;%.*s/../lib", (int)(slash - path), path, (int)(slash - path), path);
        sb_script_add_search_dir(dirs);
        SDL_free(dirs);
    }
    app.test = lua_newthread(L);
    app.test_ref = luaL_ref(L, LUA_REGISTRYINDEX);
    if (luaL_loadfilex(app.test, path, "t") != LUA_OK) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", lua_tostring(app.test, -1));
        return false;
    }
    return true;
}

/* Resumes the test coroutine once per frame; it yields to wait for the next frame. */
static void step_test(void) {
    int nres;
    int rc = lua_resume(app.test, NULL, 0, &nres);
    if (rc == LUA_YIELD) {
        lua_pop(app.test, nres);
        return;
    }
    if (rc != LUA_OK) {
        luaL_traceback(app.test, app.test, lua_tostring(app.test, -1), 0);
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "test error: %s", lua_tostring(app.test, -1));
        app.result = SDL_APP_FAILURE;
        return;
    }
    bool passed = nres == 0 || lua_toboolean(app.test, -nres);
    app.result = passed ? SDL_APP_SUCCESS : SDL_APP_FAILURE;
}

static bool create_window(void) {
#ifdef __EMSCRIPTEN__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (app.args.headless) flags |= SDL_WINDOW_HIDDEN;
    app.win = SDL_CreateWindow("Sonic Boom", app.args.width, app.args.height, flags);
    if (!app.win || !(app.gl = SDL_GL_CreateContext(app.win))) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "window/GL: %s", SDL_GetError());
        return false;
    }
    SDL_GL_SetSwapInterval(app.args.headless ? 0 : 1);
    if (!sb_gl_load() || !sb_renderer_init()) return false;
    SDL_Log("GL: %s | %s", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER));
    return true;
}

SDL_AppResult sb_app_init(int argc, char **argv) {
    char err[256];
    SDL_zero(app);
    app.main_ref = LUA_NOREF;
    app.result = SDL_APP_CONTINUE;
    if (!sb_args_parse(&app.args, argc, argv, err, sizeof err)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", err);
        return SDL_APP_FAILURE;
    }
    /* the hidden headless window never has focus; tests still need gamepad events */
    if (app.args.headless) SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    /* touches stay touches: a tap must not grab the mouse or turn the camera */
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetAppMetadata("Sonic Boom", SB_VERSION, "io.github.makesgamessteve-hash.sonic_boom");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    if (!sb_vfs_init(app.args.data_dir) || !create_window()) return SDL_APP_FAILURE;
#ifdef __EMSCRIPTEN__
    char *pref = app.args.user_dir ? NULL : SDL_strdup("/user"); /* IndexedDB mount, see web/pre.js */
#else
    char *pref = app.args.user_dir ? NULL : SDL_GetPrefPath("sonic_boom", "user");
#endif
    sb_vfs_set_user(app.args.user_dir ? app.args.user_dir : pref); /* without it, saving just fails */
    SDL_free(pref);
    sb_input_init(app.win);
    /* headless runs render audio in lockstep with frames (see iterate) unless --audio forces a device */
    sb_audio_init(!app.args.headless || app.args.audio);
    if (!sb_script_init(app.args.lua_coverage)) return SDL_APP_FAILURE;
    register_api();

    lua_State *L = sb_script_L();
    lua_getglobal(L, "require");
    lua_pushliteral(L, "main");
    if (!sb_script_pcall(1, 1)) return SDL_APP_FAILURE;
    if (!lua_istable(L, -1)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "scripts/main.lua must return a table");
        return SDL_APP_FAILURE;
    }
    app.main_ref = luaL_ref(L, LUA_REGISTRYINDEX);
    if (!call_main("init", 0)) return SDL_APP_FAILURE;
    if (app.args.run_script && !start_test(app.args.run_script)) return SDL_APP_FAILURE;
    sb_xr_init();
    app.last_ns = SDL_GetTicksNS();
    return SDL_APP_CONTINUE;
}

SDL_AppResult sb_app_iterate(void) {
#ifdef __EMSCRIPTEN__
    /* during an XR session the headset's frame loop (sb_xr_frame) drives the game */
    if (sb_xr_active() && !sb_xr_in_frame) return app.result;
#endif
    Uint64 now = SDL_GetTicksNS();
    double dt = app.args.headless ? 1.0 / 60.0 : (double)(now - app.last_ns) / 1e9;
    app.last_ns = now;
    if (dt > 0.1) dt = 0.1; /* avoid huge steps after a stall (window drag, breakpoint) */

    if (!sb_audio_has_device()) {
        static float discard[2 * 4800];
        sb_audio_render(discard, (int)(dt * SB_RATE));
    }
    lua_pushnumber(sb_script_L(), dt);
    call_main("update", 1);

    int w, h;
    SDL_GetWindowSizeInPixels(app.win, &w, &h);
    sb_renderer_frame(w, h, (float)dt);

    if (app.test) step_test();
    app.frame++;
    if (app.args.frames && app.frame >= app.args.frames && app.result == SDL_APP_CONTINUE)
        app.result = SDL_APP_SUCCESS;
    if (app.args.screenshot && app.result != SDL_APP_CONTINUE) sb_renderer_screenshot(app.args.screenshot);
    SDL_GL_SwapWindow(app.win);
    sb_input_end_frame();
    return app.result;
}

SDL_AppResult sb_app_event(SDL_Event *ev) {
    if (ev->type == SDL_EVENT_QUIT) return SDL_APP_SUCCESS;
    sb_input_event(ev);
    if (sb_input_push_event(sb_script_L(), ev)) call_main("event", 1);
    return SDL_APP_CONTINUE;
}

void sb_app_quit(SDL_AppResult result) {
    if (sb_script_L()) call_main("quit", 0);
    sb_script_shutdown();
    sb_renderer_shutdown();
    sb_input_shutdown();
    sb_audio_shutdown();
    sb_vfs_shutdown();
    if (app.gl) SDL_GL_DestroyContext(app.gl);
    if (app.win) SDL_DestroyWindow(app.win);
    SDL_Quit();
}
