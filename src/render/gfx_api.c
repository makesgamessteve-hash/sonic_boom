/* sb.gfx.*: Lua bindings for the renderer, voxel grids and the material palette. */
#include "render/renderer.h"
#include "render/shader.h"
#include "render/particles.h"
#include "render/overlay.h"
#include "render/gl.h"
#include "script/script.h"
#include <SDL3/SDL.h>

#define MAX_GRIDS 256

static sb_material g_palette[256];
static sb_voxels *g_grids[MAX_GRIDS];

static float field(lua_State *L, int t, const char *k, float def) {
    lua_getfield(L, t, k);
    float v = (float)luaL_optnumber(L, -1, def);
    lua_pop(L, 1);
    return v;
}

/* Reads the array { a, b, ... } in field k of table t into v[0..n), keeping v where missing. */
static void fieldn(lua_State *L, int t, const char *k, float *v, int n) {
    if (lua_getfield(L, t, k) == LUA_TTABLE) {
        for (int i = 0; i < n; i++) {
            lua_geti(L, -1, i + 1);
            v[i] = (float)luaL_optnumber(L, -1, v[i]);
            lua_pop(L, 1);
        }
    }
    lua_pop(L, 1);
}

static sb_vec3 field3(lua_State *L, int t, const char *k, sb_vec3 def) {
    float v[3] = { def.x, def.y, def.z };
    fieldn(L, t, k, v, 3);
    return sb_v3(v[0], v[1], v[2]);
}

/* camera{ pos = {x,y,z}, yaw, pitch, fov (degrees) } */
static int l_camera(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    sb_view *v = sb_renderer_view();
    v->cam_pos = field3(L, 1, "pos", v->cam_pos);
    v->yaw = field(L, 1, "yaw", v->yaw);
    v->pitch = field(L, 1, "pitch", v->pitch);
    v->fov = field(L, 1, "fov", v->fov * 180.0f / 3.14159265f) * 3.14159265f / 180.0f;
    return 0;
}

/* environment{ sun_dir, sun_color, sky, ground, fog_color, fog_density, fog_height, fog_noise, water, time } */
static int l_environment(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    sb_view *v = sb_renderer_view();
    v->sun_dir = field3(L, 1, "sun_dir", v->sun_dir);
    v->sun_color = field3(L, 1, "sun_color", v->sun_color);
    v->sky = field3(L, 1, "sky", v->sky);
    v->ground = field3(L, 1, "ground", v->ground);
    fieldn(L, 1, "fog_color", v->fog_color, 3);
    v->fog_density = field(L, 1, "fog_density", v->fog_density);
    v->fog_height = field(L, 1, "fog_height", v->fog_height);
    v->fog_noise = field(L, 1, "fog_noise", v->fog_noise);
    int w = lua_getfield(L, 1, "water"); /* water = false | { level, color = {r,g,b}, clarity } */
    if (w == LUA_TBOOLEAN) v->water = lua_toboolean(L, -1);
    if (w == LUA_TTABLE) {
        v->water = true;
        v->water_level = field(L, -1, "level", v->water_level);
        fieldn(L, -1, "color", v->water_color, 3);
        v->water_clarity = field(L, -1, "clarity", v->water_clarity);
    }
    lua_pop(L, 1);
    v->time = field(L, 1, "time", v->time);
    return 0;
}

/* settings{ height = 270, dither = 0.6, exposure = 1, bloom = 0.5, quality = 1 } */
static int l_settings(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    sb_view *v = sb_renderer_view();
    v->low_height = (int)field(L, 1, "height", (float)v->low_height);
    v->dither = field(L, 1, "dither", v->dither);
    v->exposure = field(L, 1, "exposure", v->exposure);
    v->bloom = field(L, 1, "bloom", v->bloom);
    v->quality = SDL_clamp((int)field(L, 1, "quality", (float)v->quality), 0, 2);
    return 0;
}

static int l_palette(lua_State *L) {
    int i = (int)luaL_checkinteger(L, 1);
    luaL_argcheck(L, i >= 1 && i <= 255, 1, "palette index must be 1..255");
    g_palette[i] = (sb_material){
        (uint8_t)(SDL_clamp(luaL_checknumber(L, 2), 0, 1) * 255), (uint8_t)(SDL_clamp(luaL_checknumber(L, 3), 0, 1) * 255),
        (uint8_t)(SDL_clamp(luaL_checknumber(L, 4), 0, 1) * 255), (uint8_t)(SDL_clamp(luaL_optnumber(L, 5, 0), 0, 1) * 255),
        (uint8_t)(SDL_clamp(luaL_optnumber(L, 6, 0.8), 0, 1) * 255),
    };
    return 0;
}

static sb_voxels *grid_arg(lua_State *L, int idx) {
    lua_Integer id = luaL_checkinteger(L, idx);
    luaL_argcheck(L, id >= 1 && id <= MAX_GRIDS && g_grids[id - 1], idx, "not a voxel grid");
    return g_grids[id - 1];
}

static int l_voxels(lua_State *L) {
    int sx = (int)luaL_checkinteger(L, 1), sy = (int)luaL_checkinteger(L, 2), sz = (int)luaL_checkinteger(L, 3);
    for (int i = 0; i < MAX_GRIDS; i++) {
        if (g_grids[i]) continue;
        g_grids[i] = sb_voxels_new(sx, sy, sz);
        if (!g_grids[i]) return luaL_error(L, "bad voxel grid size %dx%dx%d", sx, sy, sz);
        lua_pushinteger(L, i + 1);
        return 1;
    }
    return luaL_error(L, "too many voxel grids");
}

static int l_voxels_free(lua_State *L) {
    sb_voxels *v = grid_arg(L, 1);
    sb_voxels_free(v);
    g_grids[lua_tointeger(L, 1) - 1] = NULL;
    return 0;
}

static int l_voxel_set(lua_State *L) {
    sb_voxels_set(grid_arg(L, 1), (int)luaL_checkinteger(L, 2), (int)luaL_checkinteger(L, 3),
                  (int)luaL_checkinteger(L, 4), (uint8_t)luaL_checkinteger(L, 5));
    return 0;
}

static int l_voxel_get(lua_State *L) {
    lua_pushinteger(L, sb_voxels_get(grid_arg(L, 1), (int)luaL_checkinteger(L, 2), (int)luaL_checkinteger(L, 3),
                                     (int)luaL_checkinteger(L, 4)));
    return 1;
}

static int l_voxel_fill(lua_State *L) {
    int c[6];
    for (int i = 0; i < 6; i++) c[i] = (int)luaL_checkinteger(L, i + 2);
    sb_voxels_fill(grid_arg(L, 1), c[0], c[1], c[2], c[3], c[4], c[5], (uint8_t)luaL_checkinteger(L, 8));
    return 0;
}

static int push_mesh(lua_State *L, sb_meshbuf *b) {
    int id = sb_renderer_mesh(b);
    sb_meshbuf_free(b);
    if (id) lua_pushinteger(L, id);
    else lua_pushnil(L);
    return 1;
}

/* mesh_voxels(grid, voxel_size [, ox, oy, oz]) -> mesh id (nil if the grid is empty) */
static int l_mesh_voxels(lua_State *L) {
    sb_meshbuf b = { 0 };
    sb_voxels_mesh(grid_arg(L, 1), g_palette, (float)luaL_optnumber(L, 2, 1.0), &b);
    float off[3] = { (float)luaL_optnumber(L, 3, 0), (float)luaL_optnumber(L, 4, 0), (float)luaL_optnumber(L, 5, 0) };
    for (int i = 0; i < b.vcount; i++)
        for (int k = 0; k < 3; k++) b.v[i].pos[k] += off[k];
    return push_mesh(L, &b);
}

/* mesh_box(sx, sy, sz, palette_index) -> mesh id, box centred on x/z with its base at y = 0 */
static int l_mesh_box(lua_State *L) {
    float sx = (float)luaL_checknumber(L, 1), sy = (float)luaL_checknumber(L, 2), sz = (float)luaL_checknumber(L, 3);
    int c = (int)luaL_checkinteger(L, 4);
    luaL_argcheck(L, c >= 0 && c <= 255, 4, "palette index must be 0..255");
    float lo[3] = { -sx / 2, 0, -sz / 2 }, hi[3] = { sx / 2, sy, sz / 2 };
    sb_meshbuf b = { 0 };
    sb_meshbuf_box(&b, lo, hi, g_palette[c]);
    return push_mesh(L, &b);
}

static int l_mesh_free(lua_State *L) { sb_renderer_mesh_free((int)luaL_checkinteger(L, 1)); return 0; }

static int l_instance(lua_State *L) {
    int id = sb_renderer_instance((int)luaL_checkinteger(L, 1));
    if (!id) return luaL_error(L, "not a mesh");
    lua_pushinteger(L, id);
    return 1;
}

/* place(inst, x, y, z [, yaw, scale_x, scale_y, scale_z]) */
static int l_place(lua_State *L) {
    sb_vec3 p = sb_v3((float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4));
    float yaw = (float)luaL_optnumber(L, 5, 0), sx = (float)luaL_optnumber(L, 6, 1);
    sb_vec3 s = sb_v3(sx, (float)luaL_optnumber(L, 7, sx), (float)luaL_optnumber(L, 8, sx));
    lua_pushboolean(L, sb_renderer_instance_set((int)luaL_checkinteger(L, 1), sb_mat4_trs(p, yaw, s)));
    return 1;
}

static int l_tint(lua_State *L) {
    lua_pushboolean(L, sb_renderer_instance_tint((int)luaL_checkinteger(L, 1), (float)luaL_checknumber(L, 2),
                                                 (float)luaL_checknumber(L, 3), (float)luaL_checknumber(L, 4),
                                                 (float)luaL_optnumber(L, 5, 0)));
    return 1;
}

static int l_show(lua_State *L) {
    lua_pushboolean(L, sb_renderer_instance_visible((int)luaL_checkinteger(L, 1), lua_toboolean(L, 2)));
    return 1;
}

/* transform(inst, matrix[, sx, sy, sz]): places an instance by a column-major world matrix (16 numbers),
   scaled along its axes first */
static int l_transform(lua_State *L) {
    luaL_checktype(L, 2, LUA_TTABLE);
    sb_mat4 m;
    for (int i = 0; i < 16; i++) {
        lua_rawgeti(L, 2, i + 1);
        m.m[i] = (float)luaL_checknumber(L, -1);
        lua_pop(L, 1);
    }
    float s[3] = { (float)luaL_optnumber(L, 3, 1), (float)luaL_optnumber(L, 4, 1), (float)luaL_optnumber(L, 5, 1) };
    for (int c = 0; c < 3; c++)
        for (int r = 0; r < 3; r++) m.m[c * 4 + r] *= s[c];
    lua_pushboolean(L, sb_renderer_instance_set((int)luaL_checkinteger(L, 1), m));
    return 1;
}

static int l_remove(lua_State *L) { sb_renderer_instance_free((int)luaL_checkinteger(L, 1)); return 0; }

static int l_light(lua_State *L) {
    int id = sb_renderer_light();
    if (!id) return luaL_error(L, "too many lights (max %d)", SB_MAX_LIGHTS);
    lua_pushinteger(L, id);
    return 1;
}

/* light_set(id, x, y, z, r, g, b, radius) */
static int l_light_set(lua_State *L) {
    float a[7];
    for (int i = 0; i < 7; i++) a[i] = (float)luaL_checknumber(L, i + 2);
    lua_pushboolean(L, sb_renderer_light_set((int)luaL_checkinteger(L, 1), sb_v3(a[0], a[1], a[2]),
                                             sb_v3(a[3], a[4], a[5]), a[6]));
    return 1;
}

static int l_light_free(lua_State *L) { sb_renderer_light_free((int)luaL_checkinteger(L, 1)); return 0; }

/* --- particle emitters ----------------------------------------------------- */

/* Applies the fields present in table t to emitter e. */
static void emitter_fields(lua_State *L, int t, sb_emitter *e) {
    fieldn(L, t, "pos", e->pos, 3);
    fieldn(L, t, "spread", e->spread, 3);
    fieldn(L, t, "vel", e->vel, 3);
    fieldn(L, t, "accel", e->accel, 3);
    fieldn(L, t, "color0", e->color0, 4);
    fieldn(L, t, "color1", e->color1, 4);
    float size[2] = { e->size0, e->size1 };
    fieldn(L, t, "size", size, 2);
    e->size0 = size[0];
    e->size1 = size[1];
    e->vel_spread = field(L, t, "vel_spread", e->vel_spread);
    e->drag = field(L, t, "drag", e->drag);
    e->turbulence = field(L, t, "turbulence", e->turbulence);
    e->rate = field(L, t, "rate", e->rate);
    e->life = field(L, t, "life", e->life);
    e->life_spread = field(L, t, "life_spread", e->life_spread);
    e->emissive = field(L, t, "emissive", e->emissive);
    if (lua_getfield(L, t, "active") != LUA_TNIL) e->active = lua_toboolean(L, -1);
    lua_pop(L, 1);
}

/* emitter{ pos, spread, vel, vel_spread, accel, drag, turbulence, rate, life, life_spread,
            size = {start, end}, color0 = {r,g,b,a}, color1, emissive, active } -> id */
static int l_emitter(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    int id = sb_particles_emitter();
    if (!id) return luaL_error(L, "too many emitters (max %d)", SB_MAX_EMITTERS);
    emitter_fields(L, 1, sb_particles_get(id));
    lua_pushinteger(L, id);
    return 1;
}

static int l_emitter_set(lua_State *L) {
    sb_emitter *e = sb_particles_get((int)luaL_checkinteger(L, 1));
    luaL_checktype(L, 2, LUA_TTABLE);
    if (e) emitter_fields(L, 2, e);
    lua_pushboolean(L, e != NULL);
    return 1;
}

static int l_emitter_free(lua_State *L) { sb_particles_free((int)luaL_checkinteger(L, 1)); return 0; }

static int l_burst(lua_State *L) {
    sb_particles_burst((int)luaL_checkinteger(L, 1), (int)luaL_checkinteger(L, 2));
    return 0;
}

/* --- 2D overlay ------------------------------------------------------------- */

static void color_args(lua_State *L, int i, float c[4]) {
    for (int k = 0; k < 4; k++) c[k] = (float)luaL_optnumber(L, i + k, 1);
}

/* rect(x, y, w, h [, r, g, b, a]) in window pixels, top-left origin, drawn over this frame */
static int l_rect(lua_State *L) {
    float c[4];
    color_args(L, 5, c);
    sb_overlay_rect((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3),
                    (float)luaL_checknumber(L, 4), c);
    return 0;
}

/* text(x, y, string [, scale, r, g, b, a]) -> width in pixels; glyphs are 8 * scale pixels */
static int l_text(lua_State *L) {
    float c[4];
    color_args(L, 5, c);
    lua_pushnumber(L, sb_overlay_text((float)luaL_checknumber(L, 1), (float)luaL_checknumber(L, 2),
                                      luaL_checkstring(L, 3), (float)luaL_optnumber(L, 4, 1), c));
    return 1;
}

/* screen() -> width, height of the 2D overlay in pixels: the window, or the XR panel */
static int l_screen(lua_State *L) {
    int ww = 1, wh = 1, w, h;
    SDL_GetWindowSizeInPixels(SDL_GL_GetCurrentWindow(), &ww, &wh);
    sb_renderer_overlay_size(ww, wh, &w, &h);
    lua_pushinteger(L, w);
    lua_pushinteger(L, h);
    return 2;
}

static int l_stats(lua_State *L) {
    sb_render_stats s = sb_renderer_stats();
    lua_createtable(L, 0, 5);
    lua_pushinteger(L, s.draws); lua_setfield(L, -2, "draws");
    lua_pushinteger(L, s.triangles); lua_setfield(L, -2, "triangles");
    lua_pushinteger(L, s.lights); lua_setfield(L, -2, "lights");
    lua_pushinteger(L, s.particles); lua_setfield(L, -2, "particles");
    lua_pushinteger(L, sb_overlay_count()); lua_setfield(L, -2, "overlay");
    lua_pushinteger(L, s.width); lua_setfield(L, -2, "width");
    lua_pushinteger(L, s.height); lua_setfield(L, -2, "height");
    lua_pushinteger(L, s.eyes); lua_setfield(L, -2, "eyes");
    lua_pushboolean(L, s.panel); lua_setfield(L, -2, "panel");
    return 1;
}

/* ray(x, y) -> dx, dy, dz: direction through window pixel (x, y) */
static int l_ray(lua_State *L) {
    SDL_Window *w = SDL_GL_GetCurrentWindow();
    int ww = 1, wh = 1;
    SDL_GetWindowSizeInPixels(w, &ww, &wh); /* same pixels as sb.gfx.screen and the overlay */
    sb_vec3 d = sb_renderer_ray((float)luaL_optnumber(L, 1, ww / 2.0), (float)luaL_optnumber(L, 2, wh / 2.0), ww, wh);
    lua_pushnumber(L, d.x);
    lua_pushnumber(L, d.y);
    lua_pushnumber(L, d.z);
    return 3;
}

/* --- test-only helpers (registered with --run) --------------------------- */

/* Saves the window's back buffer as PNG (call after rendering, before the swap). */
bool sb_renderer_screenshot(const char *path) {
    int w, h;
    SDL_GetWindowSizeInPixels(SDL_GL_GetCurrentWindow(), &w, &h);
    SDL_Surface *s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ABGR8888);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
    SDL_FlipSurface(s, SDL_FLIP_VERTICAL);
    bool ok = SDL_SavePNG(s, path);
    SDL_DestroySurface(s);
    return ok;
}

static int l_test_screenshot(lua_State *L) {
    lua_pushboolean(L, sb_renderer_screenshot(luaL_checkstring(L, 1)));
    return 1;
}

static int l_test_shader(lua_State *L) {
    char err[1024];
    GLuint p = sb_shader_compile(luaL_checkstring(L, 1), luaL_checkstring(L, 2), err, sizeof err);
    if (p) glDeleteProgram(p);
    lua_pushboolean(L, p != 0);
    lua_pushstring(L, err);
    return 2;
}

void sb_renderer_register_test_api(void) {
    static const luaL_Reg funcs[] = { { "screenshot", l_test_screenshot }, { "shader", l_test_shader }, { NULL, NULL } };
    sb_script_register("test", funcs);
}

void sb_renderer_register_api(void) {
    static const luaL_Reg funcs[] = {
        { "camera", l_camera }, { "environment", l_environment }, { "settings", l_settings },
        { "palette", l_palette }, { "voxels", l_voxels }, { "voxels_free", l_voxels_free },
        { "voxel_set", l_voxel_set }, { "voxel_get", l_voxel_get }, { "voxel_fill", l_voxel_fill },
        { "mesh_voxels", l_mesh_voxels }, { "mesh_box", l_mesh_box }, { "mesh_free", l_mesh_free },
        { "instance", l_instance }, { "place", l_place }, { "tint", l_tint }, { "show", l_show },
        { "remove", l_remove }, { "light", l_light }, { "light_set", l_light_set }, { "light_free", l_light_free },
        { "emitter", l_emitter }, { "emitter_set", l_emitter_set }, { "emitter_free", l_emitter_free },
        { "burst", l_burst }, { "rect", l_rect }, { "text", l_text }, { "screen", l_screen }, { "transform", l_transform }, { "stats", l_stats }, { "ray", l_ray }, { NULL, NULL },
    };
    sb_script_register("gfx", funcs);
    for (int i = 0; i < MAX_GRIDS; i++) {
        sb_voxels_free(g_grids[i]);
        g_grids[i] = NULL;
    }
    SDL_zeroa(g_palette);
}
