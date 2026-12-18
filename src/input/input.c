#include "input/input.h"
#include "script/script.h"

#define SB_MAX_TOUCHES 10

typedef struct { SDL_FingerID id; float x, y, dx, dy; } sb_touch;

static struct {
    SDL_Window *win;
    bool keys[SDL_SCANCODE_COUNT];   /* own copy so injected test events count too */
    float mouse_dx, mouse_dy, wheel;
    SDL_Gamepad *pad;
    sb_touch touches[SB_MAX_TOUCHES];
    int touch_count;
} in;

void sb_input_init(SDL_Window *win) {
    SDL_zero(in);
    in.win = win;
}

void sb_input_shutdown(void) {
    if (in.pad) SDL_CloseGamepad(in.pad);
    in.pad = NULL;
}

static int find_touch(SDL_FingerID id) {
    for (int i = 0; i < in.touch_count; i++)
        if (in.touches[i].id == id) return i;
    return -1;
}

void sb_input_event(const SDL_Event *ev) {
    switch (ev->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (ev->key.scancode < SDL_SCANCODE_COUNT) in.keys[ev->key.scancode] = ev->key.down;
        break;
    case SDL_EVENT_MOUSE_MOTION:
        in.mouse_dx += ev->motion.xrel;
        in.mouse_dy += ev->motion.yrel;
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        in.wheel += ev->wheel.y;
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        if (!in.pad) in.pad = SDL_OpenGamepad(ev->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        if (in.pad && SDL_GetGamepadID(in.pad) == ev->gdevice.which) {
            SDL_CloseGamepad(in.pad);
            in.pad = NULL;
        }
        break;
    case SDL_EVENT_FINGER_DOWN:
        if (in.touch_count < SB_MAX_TOUCHES && find_touch(ev->tfinger.fingerID) < 0)
            in.touches[in.touch_count++] = (sb_touch){ ev->tfinger.fingerID, ev->tfinger.x, ev->tfinger.y, 0, 0 };
        break;
    case SDL_EVENT_FINGER_MOTION: {
        int i = find_touch(ev->tfinger.fingerID);
        if (i >= 0) {
            in.touches[i].x = ev->tfinger.x;
            in.touches[i].y = ev->tfinger.y;
            in.touches[i].dx += ev->tfinger.dx;
            in.touches[i].dy += ev->tfinger.dy;
        }
        break;
    }
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED: {
        int i = find_touch(ev->tfinger.fingerID);
        if (i >= 0) in.touches[i] = in.touches[--in.touch_count];
        break;
    }
    default:
        break;
    }
}

void sb_input_end_frame(void) {
    in.mouse_dx = in.mouse_dy = in.wheel = 0;
    for (int i = 0; i < in.touch_count; i++) in.touches[i].dx = in.touches[i].dy = 0;
}

static void set_str(lua_State *L, const char *k, const char *v) { lua_pushstring(L, v); lua_setfield(L, -2, k); }
static void set_num(lua_State *L, const char *k, double v) { lua_pushnumber(L, v); lua_setfield(L, -2, k); }

int sb_input_push_event(lua_State *L, const SDL_Event *ev) {
    switch (ev->type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        lua_newtable(L);
        set_str(L, "type", ev->type == SDL_EVENT_KEY_DOWN ? "key_down" : "key_up");
        set_str(L, "key", SDL_GetKeyName(ev->key.key));
        set_str(L, "scancode", SDL_GetScancodeName(ev->key.scancode));
        lua_pushboolean(L, ev->key.repeat); lua_setfield(L, -2, "rep");
        /* Cmd on macOS counts as ctrl, so Ctrl+S / Cmd+S both save */
        lua_pushboolean(L, (ev->key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0); lua_setfield(L, -2, "ctrl");
        lua_pushboolean(L, (ev->key.mod & SDL_KMOD_SHIFT) != 0); lua_setfield(L, -2, "shift");
        lua_pushboolean(L, (ev->key.mod & SDL_KMOD_ALT) != 0); lua_setfield(L, -2, "alt");
        return 1;
    case SDL_EVENT_TEXT_INPUT:
        lua_newtable(L);
        set_str(L, "type", "text");
        set_str(L, "text", ev->text.text);
        return 1;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        lua_newtable(L);
        set_str(L, "type", ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN ? "mouse_down" : "mouse_up");
        set_num(L, "button", ev->button.button);
        set_num(L, "x", ev->button.x);
        set_num(L, "y", ev->button.y);
        return 1;
    case SDL_EVENT_FINGER_DOWN:
    case SDL_EVENT_FINGER_UP:
        lua_newtable(L);
        set_str(L, "type", ev->type == SDL_EVENT_FINGER_DOWN ? "touch_down" : "touch_up");
        set_num(L, "id", (double)ev->tfinger.fingerID);
        set_num(L, "x", ev->tfinger.x);
        set_num(L, "y", ev->tfinger.y);
        return 1;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        lua_newtable(L);
        set_str(L, "type", ev->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ? "pad_down" : "pad_up");
        set_str(L, "button", SDL_GetGamepadStringForButton((SDL_GamepadButton)ev->gbutton.button));
        return 1;
    default:
        return 0;
    }
}

/* --- Lua API ------------------------------------------------------------ */

static int l_down(lua_State *L) {
    SDL_Scancode sc = SDL_GetScancodeFromName(luaL_checkstring(L, 1));
    lua_pushboolean(L, in.keys[sc]); /* SDL_SCANCODE_UNKNOWN (0) is never set */
    return 1;
}

static int l_mouse(lua_State *L) {
    float x, y;
    SDL_MouseButtonFlags b = SDL_GetMouseState(&x, &y);
    lua_pushnumber(L, in.mouse_dx);
    lua_pushnumber(L, in.mouse_dy);
    lua_pushinteger(L, (lua_Integer)b);
    lua_pushnumber(L, in.wheel);
    return 4;
}

static int l_capture_mouse(lua_State *L) {
    lua_pushboolean(L, SDL_SetWindowRelativeMouseMode(in.win, lua_toboolean(L, 1)));
    return 1;
}

static int l_axis(lua_State *L) {
    SDL_GamepadAxis a = SDL_GetGamepadAxisFromString(luaL_checkstring(L, 1));
    double v = 0;
    if (in.pad && a != SDL_GAMEPAD_AXIS_INVALID) v = SDL_GetGamepadAxis(in.pad, a) / 32767.0;
    lua_pushnumber(L, v);
    return 1;
}

static int l_button(lua_State *L) {
    SDL_GamepadButton b = SDL_GetGamepadButtonFromString(luaL_checkstring(L, 1));
    lua_pushboolean(L, in.pad && b != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(in.pad, b));
    return 1;
}

static int l_touches(lua_State *L) {
    lua_createtable(L, in.touch_count, 0);
    for (int i = 0; i < in.touch_count; i++) {
        lua_createtable(L, 0, 5);
        set_num(L, "id", (double)in.touches[i].id);
        set_num(L, "x", in.touches[i].x);
        set_num(L, "y", in.touches[i].y);
        set_num(L, "dx", in.touches[i].dx);
        set_num(L, "dy", in.touches[i].dy);
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}

static int l_text_input(lua_State *L) {
    lua_pushboolean(L, lua_toboolean(L, 1) ? SDL_StartTextInput(in.win) : SDL_StopTextInput(in.win));
    return 1;
}

/* Test hook: injects a synthetic event through SDL's real event queue. */
static int l_inject(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    const char *type = (lua_getfield(L, 1, "type"), luaL_checkstring(L, -1));
    SDL_Event ev;
    SDL_zero(ev);
    lua_getfield(L, 1, "x"); lua_getfield(L, 1, "y"); lua_getfield(L, 1, "id");
    float x = (float)luaL_optnumber(L, -3, 0), y = (float)luaL_optnumber(L, -2, 0);
    SDL_FingerID id = (SDL_FingerID)luaL_optinteger(L, -1, 1);
    if (SDL_strcmp(type, "key_down") == 0 || SDL_strcmp(type, "key_up") == 0) {
        lua_getfield(L, 1, "key");
        SDL_Scancode sc = SDL_GetScancodeFromName(luaL_checkstring(L, -1));
        ev.type = type[4] == 'd' ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        ev.key.scancode = sc;
        ev.key.key = SDL_GetKeyFromScancode(sc, SDL_KMOD_NONE, false);
        ev.key.down = ev.type == SDL_EVENT_KEY_DOWN;
        lua_getfield(L, 1, "ctrl");
        if (lua_toboolean(L, -1)) ev.key.mod |= SDL_KMOD_LCTRL;
    } else if (SDL_strcmp(type, "text") == 0) {
        lua_getfield(L, 1, "text");
        ev.type = SDL_EVENT_TEXT_INPUT;
        ev.text.text = SDL_strdup(luaL_checkstring(L, -1)); /* shortcut: leaks the test string, fine for tests */
    } else if (SDL_strcmp(type, "mouse_motion") == 0) {
        ev.type = SDL_EVENT_MOUSE_MOTION;
        ev.motion.xrel = x;
        ev.motion.yrel = y;
    } else if (SDL_strcmp(type, "wheel") == 0) {
        ev.type = SDL_EVENT_MOUSE_WHEEL;
        ev.wheel.y = y;
    } else if (SDL_strcmp(type, "mouse_down") == 0 || SDL_strcmp(type, "mouse_up") == 0) {
        ev.type = type[6] == 'd' ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        ev.button.button = (Uint8)(lua_getfield(L, 1, "button"), luaL_optinteger(L, -1, 1));
        ev.button.x = x;
        ev.button.y = y;
    } else if (SDL_strncmp(type, "touch_", 6) == 0) {
        ev.type = SDL_strcmp(type, "touch_down") == 0 ? SDL_EVENT_FINGER_DOWN
                : SDL_strcmp(type, "touch_move") == 0 ? SDL_EVENT_FINGER_MOTION
                : SDL_strcmp(type, "touch_cancel") == 0 ? SDL_EVENT_FINGER_CANCELED : SDL_EVENT_FINGER_UP;
        ev.tfinger.fingerID = id;
        ev.tfinger.x = x;
        ev.tfinger.y = y;
        lua_getfield(L, 1, "dx"); lua_getfield(L, 1, "dy");
        ev.tfinger.dx = (float)luaL_optnumber(L, -2, 0);
        ev.tfinger.dy = (float)luaL_optnumber(L, -1, 0);
    } else if (SDL_strcmp(type, "pad_down") == 0 || SDL_strcmp(type, "pad_up") == 0) {
        lua_getfield(L, 1, "button");
        ev.type = type[4] == 'd' ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
        ev.gbutton.button = (Uint8)SDL_GetGamepadButtonFromString(luaL_checkstring(L, -1));
    } else if (SDL_strcmp(type, "pad_added") == 0 || SDL_strcmp(type, "pad_removed") == 0) {
        ev.type = type[4] == 'a' ? SDL_EVENT_GAMEPAD_ADDED : SDL_EVENT_GAMEPAD_REMOVED;
        ev.gdevice.which = (SDL_JoystickID)id;
    } else {
        return luaL_error(L, "unknown event type %s", type);
    }
    lua_pushboolean(L, SDL_PushEvent(&ev));
    return 1;
}

/* Test hook: attaches a virtual gamepad and sets one of its axes/buttons. */
static int l_test_pad(lua_State *L) {
    static SDL_JoystickID vid;
    static SDL_Joystick *joy;
    if (!vid) {
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
        desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1;
        desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_COUNT) - 1;
        desc.name = "Sonic Boom test pad";
        vid = SDL_AttachVirtualJoystick(&desc);
        joy = SDL_OpenJoystick(vid);
        if (!in.pad) in.pad = SDL_OpenGamepad(vid);
    }
    const char *name = luaL_checkstring(L, 1);
    double v = luaL_checknumber(L, 2);
    SDL_GamepadAxis a = SDL_GetGamepadAxisFromString(name);
    if (a != SDL_GAMEPAD_AXIS_INVALID) SDL_SetJoystickVirtualAxis(joy, a, (Sint16)(v * 32767));
    else SDL_SetJoystickVirtualButton(joy, SDL_GetGamepadButtonFromString(name), v != 0);
    SDL_UpdateJoysticks();
    lua_pushboolean(L, in.pad != NULL);
    return 1;
}

void sb_input_register_api(void) {
    static const luaL_Reg funcs[] = {
        { "down", l_down }, { "mouse", l_mouse }, { "capture_mouse", l_capture_mouse },
        { "axis", l_axis }, { "button", l_button }, { "touches", l_touches },
        { "text_input", l_text_input }, { "inject", l_inject }, { "test_pad", l_test_pad }, { NULL, NULL },
    };
    sb_script_register("input", funcs);
}
