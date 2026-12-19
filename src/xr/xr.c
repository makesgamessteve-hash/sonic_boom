#include "xr/xr.h"
#include "render/renderer.h"
#include "script/script.h"
#include "app.h"
#include <SDL3/SDL.h>

float sb_xr_state[SB_XR_FLOATS];
bool sb_xr_in_frame;

static sb_mat4 mat_at(int offset) {
    sb_mat4 m;
    SDL_memcpy(m.m, &sb_xr_state[offset], sizeof m.m);
    return m;
}

bool sb_xr_active(void) { return sb_xr_state[SB_XR_ACTIVE] != 0; }

/* World from reference space: the camera position (the player's feet in XR) turned by its yaw. */
sb_mat4 sb_xr_rig(void) {
    sb_view *v = sb_renderer_view();
    return sb_mat4_trs(v->cam_pos, v->yaw, sb_v3(1, 1, 1));
}

int sb_xr_views(sb_mat4 view[2], sb_mat4 proj[2], int viewport[2][4], unsigned *fbo) {
    if (!sb_xr_active()) return 0;
    int n = SDL_clamp((int)sb_xr_state[SB_XR_EYES], 1, 2);
    sb_mat4 inv_rig = sb_mat4_inverse(sb_xr_rig());
    for (int i = 0; i < n; i++) {
        int base = SB_XR_EYE0 + i * SB_XR_EYE_SIZE;
        view[i] = sb_mat4_mul(mat_at(base), inv_rig);
        proj[i] = mat_at(base + 16);
        for (int k = 0; k < 4; k++) viewport[i][k] = (int)sb_xr_state[base + 32 + k];
    }
    *fbo = (unsigned)sb_xr_state[SB_XR_FBO];
    return n;
}

/* --- Lua API ------------------------------------------------------------- */

static void push_mat(lua_State *L, sb_mat4 m) {
    lua_createtable(L, 16, 0);
    for (int i = 0; i < 16; i++) {
        lua_pushnumber(L, m.m[i]);
        lua_rawseti(L, -2, i + 1);
    }
}

static void set_num(lua_State *L, const char *k, double v) { lua_pushnumber(L, v); lua_setfield(L, -2, k); }

static int l_active(lua_State *L) { lua_pushboolean(L, sb_xr_active()); return 1; }

/* head() -> x, y, z, yaw, pitch in the world */
static int l_head(lua_State *L) {
    sb_mat4 h = sb_mat4_mul(sb_xr_rig(), mat_at(SB_XR_HEAD));
    sb_vec3 f = sb_v3(-h.m[8], -h.m[9], -h.m[10]);
    lua_pushnumber(L, h.m[12]);
    lua_pushnumber(L, h.m[13]);
    lua_pushnumber(L, h.m[14]);
    lua_pushnumber(L, SDL_atan2f(f.x, -f.z));
    lua_pushnumber(L, SDL_asinf(SDL_clamp(f.y, -1.0f, 1.0f)));
    return 5;
}

/* hand(i) -> nil, or { trigger, squeeze, stick_x, stick_y, a, b, stick, grip, aim, pos, dir, roll }
   for 1 = left, 2 = right; matrices are world, column-major; dir is where the hand points. */
static int l_hand(lua_State *L) {
    int i = (int)luaL_checkinteger(L, 1);
    luaL_argcheck(L, i == 1 || i == 2, 1, "hand is 1 (left) or 2 (right)");
    const float *s = &sb_xr_state[SB_XR_HAND0 + (i - 1) * SB_XR_HAND_SIZE];
    if (!sb_xr_active() || s[0] == 0) {
        lua_pushnil(L);
        return 1;
    }
    sb_mat4 rig = sb_xr_rig();
    sb_mat4 aim = sb_mat4_mul(rig, mat_at(SB_XR_HAND0 + (i - 1) * SB_XR_HAND_SIZE + 24));
    lua_createtable(L, 0, 12);
    static const char *const names[] = { "trigger", "squeeze", "stick_x", "stick_y", "a", "b", "stick" };
    for (int k = 0; k < 7; k++) set_num(L, names[k], s[k + 1]);
    push_mat(L, sb_mat4_mul(rig, mat_at(SB_XR_HAND0 + (i - 1) * SB_XR_HAND_SIZE + 8)));
    lua_setfield(L, -2, "grip");
    push_mat(L, aim);
    lua_setfield(L, -2, "aim");
    float v[3][3] = { { aim.m[12], aim.m[13], aim.m[14] }, { -aim.m[8], -aim.m[9], -aim.m[10] } };
    static const char *const vn[] = { "pos", "dir" };
    for (int k = 0; k < 2; k++) {
        lua_createtable(L, 3, 0);
        for (int c = 0; c < 3; c++) { lua_pushnumber(L, v[k][c]); lua_rawseti(L, -2, c + 1); }
        lua_setfield(L, -2, vn[k]);
    }
    set_num(L, "roll", SDL_atan2f(aim.m[1], aim.m[5])); /* twist about the pointing axis */
    return 1;
}

/* panel(matrix, width): shows the 2D overlay as a panel in the world (its centre and axes in matrix,
   facing +z), width metres wide; panel(nil) hides it. */
static int l_panel(lua_State *L) {
    if (lua_isnoneornil(L, 1)) {
        sb_renderer_panel(NULL, 0);
        return 0;
    }
    luaL_checktype(L, 1, LUA_TTABLE);
    sb_mat4 m;
    for (int i = 0; i < 16; i++) {
        lua_rawgeti(L, 1, i + 1);
        m.m[i] = (float)luaL_checknumber(L, -1);
        lua_pop(L, 1);
    }
    sb_renderer_panel(&m, (float)luaL_checknumber(L, 2));
    return 0;
}

void sb_xr_register_api(void) {
    static const luaL_Reg funcs[] = {
        { "active", l_active }, { "head", l_head }, { "hand", l_hand }, { "panel", l_panel }, { NULL, NULL },
    };
    sb_script_register("xr", funcs);
}

/* --- Test headset ---------------------------------------------------------- */

/* A pose at pos, looking along yaw/pitch, twisted by roll about its forward axis. */
static sb_mat4 pose(sb_vec3 pos, float yaw, float pitch, float roll) {
    sb_vec3 f = sb_forward(yaw, pitch);
    sb_vec3 r = sb_v3_norm(sb_v3_cross(f, sb_v3(0, 1, 0))), u = sb_v3_cross(r, f);
    sb_vec3 x = sb_v3_add(sb_v3_scale(r, SDL_cosf(roll)), sb_v3_scale(u, SDL_sinf(roll)));
    sb_vec3 y = sb_v3_sub(sb_v3_scale(u, SDL_cosf(roll)), sb_v3_scale(r, SDL_sinf(roll)));
    return (sb_mat4){ { x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, -f.x, -f.y, -f.z, 0, pos.x, pos.y, pos.z, 1 } };
}

static float num(lua_State *L, int t, const char *k, float def) {
    lua_getfield(L, t, k);
    float v = (float)luaL_optnumber(L, -1, def);
    lua_pop(L, 1);
    return v;
}

static sb_mat4 pose_arg(lua_State *L, int t) {
    return pose(sb_v3(num(L, t, "x", 0), num(L, t, "y", 0), num(L, t, "z", 0)), num(L, t, "yaw", 0),
                num(L, t, "pitch", 0), num(L, t, "roll", 0));
}

/* sb.test.xr{ head = {x, y, z, yaw, pitch}, hands = { {x, y, z, yaw, pitch, roll, trigger, squeeze, stick_x,
   stick_y, a, b, stick}, ... } } fills the frame state like a headset with side-by-side eyes;
   sb.test.xr(nil) ends the session. Positions are in the reference space. */
static int l_test_xr(lua_State *L) {
    SDL_memset(sb_xr_state, 0, sizeof sb_xr_state);
    if (lua_isnoneornil(L, 1)) return 0;
    luaL_checktype(L, 1, LUA_TTABLE);
    int w = 2, h = 1;
    SDL_GetWindowSizeInPixels(SDL_GL_GetCurrentWindow(), &w, &h);
    sb_xr_state[SB_XR_ACTIVE] = 1;
    sb_xr_state[SB_XR_EYES] = 2;
    lua_getfield(L, 1, "head");
    sb_mat4 head = lua_istable(L, -1) ? pose_arg(L, lua_gettop(L)) : pose(sb_v3(0, 1.6f, 0), 0, 0, 0);
    lua_pop(L, 1);
    SDL_memcpy(&sb_xr_state[SB_XR_HEAD], head.m, sizeof head.m);
    for (int i = 0; i < 2; i++) {
        int base = SB_XR_EYE0 + i * SB_XR_EYE_SIZE;
        sb_mat4 eye = sb_mat4_mul(head, sb_mat4_trs(sb_v3(i ? 0.032f : -0.032f, 0, 0), 0, sb_v3(1, 1, 1)));
        sb_mat4 view = sb_mat4_inverse(eye), proj = sb_mat4_perspective(1.57f, (float)(w / 2) / (float)h, 0.1f, 400);
        SDL_memcpy(&sb_xr_state[base], view.m, sizeof view.m);
        SDL_memcpy(&sb_xr_state[base + 16], proj.m, sizeof proj.m);
        float vp[4] = { (float)(i * (w / 2)), 0, (float)(w / 2), (float)h };
        SDL_memcpy(&sb_xr_state[base + 32], vp, sizeof vp);
    }
    lua_getfield(L, 1, "hands");
    for (int i = 0; i < 2 && lua_istable(L, -1); i++) {
        lua_rawgeti(L, -1, i + 1);
        if (lua_istable(L, -1)) {
            int t = lua_gettop(L);
            float *s = &sb_xr_state[SB_XR_HAND0 + i * SB_XR_HAND_SIZE];
            static const char *const names[] = { "trigger", "squeeze", "stick_x", "stick_y", "a", "b", "stick" };
            s[0] = 1;
            for (int k = 0; k < 7; k++) s[k + 1] = num(L, t, names[k], 0);
            sb_mat4 p = pose_arg(L, t);
            SDL_memcpy(&s[8], p.m, sizeof p.m);
            SDL_memcpy(&s[24], p.m, sizeof p.m);
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    return 0;
}

void sb_xr_register_test_api(void) {
    static const luaL_Reg funcs[] = { { "xr", l_test_xr }, { NULL, NULL } };
    sb_script_register("test", funcs);
}

/* --- Browser --------------------------------------------------------------- */

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
extern void sb_xr_setup(float *state); /* web/xr.js */

/* Called by web/xr.js once per XR frame, after it wrote the frame state. */
EMSCRIPTEN_KEEPALIVE void sb_xr_frame(void) {
    sb_xr_in_frame = true;
    sb_app_iterate();
    sb_xr_in_frame = false;
}

void sb_xr_init(void) { sb_xr_setup(sb_xr_state); }
#else
void sb_xr_init(void) {}
#endif
