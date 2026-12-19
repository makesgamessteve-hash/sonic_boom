#include "render/renderer.h"
#include "render/gl.h"
#include "render/shader.h"
#include "render/particles.h"
#include "render/overlay.h"
#include "xr/xr.h"
#include <SDL3/SDL.h>

#define SHADOW_SIZE 1024
#define SHADOW_EXTENT 40.0f /* half-width of the sun's shadow box in metres */
#define PANEL_W 960         /* the 2D overlay's size when it is shown as a panel in XR */
#define PANEL_H 540

typedef struct { bool used; GLuint vao, vbo, ibo; int count; } r_mesh;
typedef struct { bool used, visible; int mesh; sb_mat4 model; float tint[4]; } r_inst;
typedef struct { bool used; float pos[3], col[3], radius; } r_light;

static struct {
    bool ready;
    sb_view view;
    sb_render_stats stats;
    r_mesh *meshes; int mesh_cap;
    r_inst *insts; int inst_cap;
    r_light lights[SB_MAX_LIGHTS];
    GLuint empty_vao;
    int lw, lh;                          /* current internal resolution */
    GLuint gbuf_fbo, albedo, normal, emissive, depth;
    GLuint ssao_fbo, ssao;
    GLuint hdr_fbo, hdr;
    GLuint fwd_fbo, fwd_depth;           /* hdr + a copy of the scene depth, so forward passes can sample R.depth */
    GLuint part_vao, part_vbo;
    GLuint shadow_fbo, shadow;
    sb_mat4 viewproj, inv_viewproj, view_m, proj, shadow_vp;
    sb_vec3 eye;                         /* position of the eye being drawn */
    GLuint panel_fbo, panel;             /* XR: the overlay drawn into a texture ... */
    bool panel_on;                       /* ... and shown in the world at panel_m, panel_w metres wide */
    sb_mat4 panel_m;
    float panel_w;
    float reload_timer;
} R;

/* --- Resources ----------------------------------------------------------- */

static GLuint make_tex(GLint internal, int w, int h, GLenum format, GLenum type, GLint filter) {
    GLuint t;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, format, type, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return t;
}

static GLuint make_fbo(int n, const GLuint *colors, GLuint depth) {
    static const GLenum bufs[4] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3 };
    GLuint f;
    glGenFramebuffers(1, &f);
    glBindFramebuffer(GL_FRAMEBUFFER, f);
    for (int i = 0; i < n; i++) glFramebufferTexture2D(GL_FRAMEBUFFER, bufs[i], GL_TEXTURE_2D, colors[i], 0);
    if (depth) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
    glDrawBuffers(n, bufs);
    return f;
}

static void free_targets(void) {
    GLuint fbos[] = { R.gbuf_fbo, R.ssao_fbo, R.hdr_fbo, R.fwd_fbo };
    GLuint texs[] = { R.albedo, R.normal, R.emissive, R.depth, R.ssao, R.hdr, R.fwd_depth };
    glDeleteFramebuffers(4, fbos);
    glDeleteTextures(7, texs);
    R.gbuf_fbo = R.ssao_fbo = R.hdr_fbo = R.fwd_fbo = 0;
    R.lw = R.lh = 0;
}

static void make_targets(int w, int h) {
    free_targets();
    R.lw = w;
    R.lh = h;
    R.albedo = make_tex(GL_RGBA8, w, h, GL_RGBA, GL_UNSIGNED_BYTE, GL_NEAREST);
    R.normal = make_tex(GL_RGBA8, w, h, GL_RGBA, GL_UNSIGNED_BYTE, GL_NEAREST);
    R.emissive = make_tex(GL_RGBA8, w, h, GL_RGBA, GL_UNSIGNED_BYTE, GL_NEAREST);
    R.depth = make_tex(GL_DEPTH_COMPONENT24, w, h, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_NEAREST);
    GLuint g[3] = { R.albedo, R.normal, R.emissive };
    R.gbuf_fbo = make_fbo(3, g, R.depth);
    R.ssao = make_tex(GL_RGBA8, w, h, GL_RGBA, GL_UNSIGNED_BYTE, GL_NEAREST);
    R.ssao_fbo = make_fbo(1, &R.ssao, 0);
    R.hdr = make_tex(GL_RGBA16F, w, h, GL_RGBA, GL_HALF_FLOAT, GL_LINEAR);
    R.hdr_fbo = make_fbo(1, &R.hdr, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        /* shortcut: no float render targets (old WebGL), fall back to LDR lighting with clipped highlights */
        SDL_LogWarn(SDL_LOG_CATEGORY_RENDER, "RGBA16F not renderable, using RGBA8");
        glDeleteFramebuffers(1, &R.hdr_fbo);
        glDeleteTextures(1, &R.hdr);
        R.hdr = make_tex(GL_RGBA8, w, h, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR);
        R.hdr_fbo = make_fbo(1, &R.hdr, 0);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); /* mipmaps feed the bloom */
    R.fwd_depth = make_tex(GL_DEPTH_COMPONENT24, w, h, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_NEAREST);
    R.fwd_fbo = make_fbo(1, &R.hdr, R.fwd_depth);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

bool sb_renderer_init(void) {
    SDL_zero(R);
    R.view = (sb_view){
        .cam_pos = { 0, 2, 8 }, .fov = 70.0f * 3.14159265f / 180.0f,
        .sun_dir = { 0.4f, 0.7f, 0.3f }, .sun_color = { 3.0f, 2.6f, 2.1f },
        .sky = { 0.35f, 0.5f, 0.8f }, .ground = { 0.18f, 0.14f, 0.1f },
        .fog_color = { 0.5f, 0.55f, 0.65f }, .fog_density = 0.01f, .fog_height = 0.15f, .fog_noise = 0.5f,
        .water_color = { 0.05f, 0.25f, 0.3f }, .water_clarity = 2.0f,
        .low_height = 270, .dither = 0.6f, .exposure = 1.0f, .bloom = 0.5f, .quality = 1,
    };
    sb_particles_reset();
    sb_overlay_init();
    glGenVertexArrays(1, &R.empty_vao);
    glGenVertexArrays(1, &R.part_vao);
    glBindVertexArray(R.part_vao);
    glGenBuffers(1, &R.part_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, R.part_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(float) * SB_PARTICLE_FLOATS * SB_MAX_PARTICLES), NULL, GL_DYNAMIC_DRAW);
    for (GLuint a = 0; a < 3; a++) {
        glEnableVertexAttribArray(a);
        glVertexAttribPointer(a, 4, GL_FLOAT, GL_FALSE, sizeof(float) * SB_PARTICLE_FLOATS, (void *)(sizeof(float) * 4 * a));
        glVertexAttribDivisor(a, 1);
    }
    glBindVertexArray(0);
    R.shadow = make_tex(GL_DEPTH_COMPONENT24, SHADOW_SIZE, SHADOW_SIZE, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    R.shadow_fbo = make_fbo(0, NULL, R.shadow);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    R.ready = true;
    return true;
}

void sb_renderer_shutdown(void) {
    if (!R.ready) return;
    for (int i = 0; i < R.mesh_cap; i++) sb_renderer_mesh_free(i + 1);
    free_targets();
    glDeleteFramebuffers(1, &R.shadow_fbo);
    glDeleteTextures(1, &R.shadow);
    glDeleteVertexArrays(1, &R.empty_vao);
    glDeleteVertexArrays(1, &R.part_vao);
    sb_overlay_shutdown();
    glDeleteBuffers(1, &R.part_vbo);
    sb_shader_shutdown();
    SDL_free(R.meshes);
    SDL_free(R.insts);
    SDL_zero(R);
}

sb_view *sb_renderer_view(void) { return &R.view; }
sb_render_stats sb_renderer_stats(void) { return R.stats; }

/* --- Scene objects ------------------------------------------------------- */

#define SLOT_ALLOC(arr, cap, type)                                              \
    int id = 0;                                                                 \
    for (int i = 0; i < cap; i++)                                               \
        if (!arr[i].used) { id = i + 1; break; }                                \
    if (!id) {                                                                  \
        int ncap = cap ? cap * 2 : 64;                                          \
        arr = SDL_realloc(arr, sizeof(type) * (size_t)ncap);                    \
        SDL_memset(arr + cap, 0, sizeof(type) * (size_t)(ncap - cap));          \
        id = cap + 1;                                                           \
        cap = ncap;                                                             \
    }

int sb_renderer_mesh(const sb_meshbuf *b) {
    if (!b->vcount) return 0;
    SLOT_ALLOC(R.meshes, R.mesh_cap, r_mesh)
    r_mesh *m = &R.meshes[id - 1];
    m->used = true;
    m->count = b->icount;
    glGenVertexArrays(1, &m->vao);
    glBindVertexArray(m->vao);
    glGenBuffers(1, &m->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m->vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(sb_vertex) * (size_t)b->vcount), b->v, GL_STATIC_DRAW);
    glGenBuffers(1, &m->ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m->ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(sizeof(uint32_t) * (size_t)b->icount), b->idx, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(sb_vertex), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_BYTE, GL_TRUE, sizeof(sb_vertex), (void *)12);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(sb_vertex), (void *)16);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(sb_vertex), (void *)20);
    glBindVertexArray(0);
    return id;
}

static r_mesh *mesh_at(int id) { return id > 0 && id <= R.mesh_cap && R.meshes[id - 1].used ? &R.meshes[id - 1] : NULL; }
static r_inst *inst_at(int id) { return id > 0 && id <= R.inst_cap && R.insts[id - 1].used ? &R.insts[id - 1] : NULL; }
static r_light *light_at(int id) { return id > 0 && id <= SB_MAX_LIGHTS && R.lights[id - 1].used ? &R.lights[id - 1] : NULL; }

void sb_renderer_mesh_free(int id) {
    r_mesh *m = mesh_at(id);
    if (!m) return;
    glDeleteVertexArrays(1, &m->vao);
    glDeleteBuffers(1, &m->vbo);
    glDeleteBuffers(1, &m->ibo);
    SDL_zerop(m);
    for (int i = 0; i < R.inst_cap; i++) /* instances of a freed mesh disappear with it */
        if (R.insts[i].used && R.insts[i].mesh == id) SDL_zero(R.insts[i]);
}

int sb_renderer_instance(int mesh) {
    if (!mesh_at(mesh)) return 0;
    SLOT_ALLOC(R.insts, R.inst_cap, r_inst)
    R.insts[id - 1] = (r_inst){ true, true, mesh, sb_mat4_identity(), { 1, 1, 1, 0 } };
    return id;
}

bool sb_renderer_instance_set(int id, sb_mat4 model) {
    r_inst *in = inst_at(id);
    if (in) in->model = model;
    return in != NULL;
}

bool sb_renderer_instance_tint(int id, float r, float g, float b, float e) {
    r_inst *in = inst_at(id);
    if (in) { in->tint[0] = r; in->tint[1] = g; in->tint[2] = b; in->tint[3] = e; }
    return in != NULL;
}

bool sb_renderer_instance_visible(int id, bool visible) {
    r_inst *in = inst_at(id);
    if (in) in->visible = visible;
    return in != NULL;
}

void sb_renderer_instance_free(int id) {
    r_inst *in = inst_at(id);
    if (in) SDL_zerop(in);
}

int sb_renderer_light(void) {
    for (int i = 0; i < SB_MAX_LIGHTS; i++)
        if (!R.lights[i].used) {
            R.lights[i] = (r_light){ true, { 0, 0, 0 }, { 1, 1, 1 }, 5 };
            return i + 1;
        }
    return 0;
}

bool sb_renderer_light_set(int id, sb_vec3 p, sb_vec3 c, float radius) {
    r_light *l = light_at(id);
    if (!l) return false;
    *l = (r_light){ true, { p.x, p.y, p.z }, { c.x, c.y, c.z }, radius > 0.1f ? radius : 0.1f };
    return true;
}

void sb_renderer_light_free(int id) {
    r_light *l = light_at(id);
    if (l) SDL_zerop(l);
}

/* --- Frame --------------------------------------------------------------- */

static void u_mat(GLuint p, const char *n, sb_mat4 m) { glUniformMatrix4fv(glGetUniformLocation(p, n), 1, GL_FALSE, m.m); }
static void u_vec3(GLuint p, const char *n, sb_vec3 v) { glUniform3f(glGetUniformLocation(p, n), v.x, v.y, v.z); }
static void u_f(GLuint p, const char *n, float v) { glUniform1f(glGetUniformLocation(p, n), v); }
static void u_tex(GLuint p, const char *n, int unit, GLuint tex) {
    glActiveTexture(GL_TEXTURE0 + (GLenum)unit);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(glGetUniformLocation(p, n), unit);
}

static void draw_scene(GLuint prog) {
    GLint lm = glGetUniformLocation(prog, "u_model"), lt = glGetUniformLocation(prog, "u_tint");
    for (int i = 0; i < R.inst_cap; i++) {
        r_inst *in = &R.insts[i];
        if (!in->used || !in->visible) continue;
        r_mesh *m = &R.meshes[in->mesh - 1];
        glUniformMatrix4fv(lm, 1, GL_FALSE, in->model.m);
        glUniform4fv(lt, 1, in->tint);
        glBindVertexArray(m->vao);
        glDrawElements(GL_TRIANGLES, m->count, GL_UNSIGNED_INT, 0);
        R.stats.draws++;
        R.stats.triangles += m->count / 3;
    }
}

/* Sun, sky and point light uniforms shared by the lighting, fog and particle shaders. */
static void u_lights(GLuint p) {
    sb_view *v = &R.view;
    u_mat(p, "u_inv_viewproj", R.inv_viewproj);
    u_mat(p, "u_shadow_vp", R.shadow_vp);
    u_tex(p, "u_shadow", 5, R.shadow);
    u_vec3(p, "u_cam", R.eye);
    u_vec3(p, "u_sun_dir", sb_v3_norm(v->sun_dir));
    u_vec3(p, "u_sun_col", v->sun_color);
    u_vec3(p, "u_sky", v->sky);
    u_vec3(p, "u_ground", v->ground);
    glUniform4f(glGetUniformLocation(p, "u_fog"), v->fog_color[0], v->fog_color[1], v->fog_color[2], v->fog_density);
    u_f(p, "u_fog_height", v->fog_height);
    u_f(p, "u_time", v->time);
    float lpos[SB_MAX_LIGHTS * 4], lcol[SB_MAX_LIGHTS * 4];
    int n = 0;
    for (int i = 0; i < SB_MAX_LIGHTS; i++) {
        if (!R.lights[i].used) continue;
        SDL_memcpy(&lpos[n * 4], R.lights[i].pos, sizeof(float) * 3);
        lpos[n * 4 + 3] = R.lights[i].radius;
        SDL_memcpy(&lcol[n * 4], R.lights[i].col, sizeof(float) * 3);
        lcol[n * 4 + 3] = 0;
        n++;
    }
    R.stats.lights = n;
    glUniform1i(glGetUniformLocation(p, "u_nlights"), n);
    if (n) {
        glUniform4fv(glGetUniformLocation(p, "u_lpos"), n, lpos);
        glUniform4fv(glGetUniformLocation(p, "u_lcol"), n, lcol);
    }
}

static void fullscreen(void) {
    glBindVertexArray(R.empty_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

/* One rendered view: the window, or one eye of a headset. */
typedef struct { sb_mat4 view, proj; GLuint fbo; int x, y, w, h; } r_eye;

static void set_eye(const r_eye *e) {
    R.view_m = e->view;
    R.proj = e->proj;
    R.viewproj = sb_mat4_mul(R.proj, R.view_m);
    R.inv_viewproj = sb_mat4_inverse(R.viewproj);
    sb_mat4 iv = sb_mat4_inverse(e->view);
    R.eye = sb_v3(iv.m[12], iv.m[13], iv.m[14]);
}

static void setup_shadow(void) {
    sb_view *v = &R.view;
    sb_vec3 fwd = sb_forward(v->yaw, v->pitch);
    /* sun shadow box centred ahead of the camera, snapped to shadow texels to avoid shimmering */
    sb_vec3 sun = sb_v3_norm(v->sun_dir);
    sb_vec3 up = SDL_fabsf(sun.y) > 0.99f ? sb_v3(0, 0, 1) : sb_v3(0, 1, 0);
    sb_vec3 center = sb_v3_add(v->cam_pos, sb_v3_scale(sb_v3(fwd.x, 0, fwd.z), SHADOW_EXTENT * 0.5f));
    sb_mat4 lv = sb_mat4_look_at(sb_v3(0, 0, 0), sb_v3_scale(sun, -1), up);
    sb_vec3 c = sb_mat4_mul_point(lv, center);
    float texel = 2.0f * SHADOW_EXTENT / SHADOW_SIZE;
    c.x = SDL_floorf(c.x / texel) * texel;
    c.y = SDL_floorf(c.y / texel) * texel;
    sb_mat4 lp = sb_mat4_ortho(c.x - SHADOW_EXTENT, c.x + SHADOW_EXTENT, c.y - SHADOW_EXTENT, c.y + SHADOW_EXTENT,
                               -c.z - 150.0f, -c.z + 150.0f);
    R.shadow_vp = sb_mat4_mul(lp, lv);
}

static void draw_view(const r_eye *e);

void sb_renderer_overlay_size(int win_w, int win_h, int *w, int *h) {
    *w = sb_xr_active() ? PANEL_W : win_w;
    *h = sb_xr_active() ? PANEL_H : win_h;
}

void sb_renderer_panel(const sb_mat4 *m, float width) {
    R.panel_on = m != NULL;
    if (m) R.panel_m = *m;
    R.panel_w = width;
}

void sb_renderer_frame(int win_w, int win_h, float dt) {
    sb_view *v = &R.view;
    R.stats = (sb_render_stats){ 0 };
    v->time += dt;
    sb_particles_update(dt);
    R.reload_timer += dt;
    if (R.reload_timer > 1.0f) { R.reload_timer = 0; sb_shader_check_reload(); }
    if (win_w < 1 || win_h < 1) return;

    r_eye eyes[2];
    sb_mat4 xv[2], xp[2];
    int vp[2][4];
    unsigned xfbo = 0;
    int n = sb_xr_views(xv, xp, vp, &xfbo);
    for (int i = 0; i < n; i++) eyes[i] = (r_eye){ xv[i], xp[i], xfbo, vp[i][0], vp[i][1], vp[i][2], vp[i][3] };
    if (!n) {
        sb_vec3 fwd = sb_forward(v->yaw, v->pitch);
        eyes[0] = (r_eye){ sb_mat4_look_at(v->cam_pos, sb_v3_add(v->cam_pos, fwd), sb_v3(0, 1, 0)),
                           sb_mat4_perspective(v->fov, (float)win_w / (float)win_h, 0.1f, 400.0f), 0, 0, 0, win_w, win_h };
    }
    int lh = SDL_clamp(v->low_height, 90, 1080);
    int lw = SDL_max(1, (int)((float)lh * (float)eyes[0].w / (float)SDL_max(1, eyes[0].h) + 0.5f));
    if (lw != R.lw || lh != R.lh) make_targets(lw, lh);
    R.stats.width = lw;
    R.stats.height = lh;
    R.stats.eyes = n ? n : 1;
    setup_shadow();

    GLuint geom = sb_shader_get("geom", "geom"), shadow = sb_shader_get("geom", "shadow");
    GLuint ssao = sb_shader_get("fullscreen", "ssao"), light = sb_shader_get("fullscreen", "light");
    GLuint post = sb_shader_get("fullscreen", "post"), fog = sb_shader_get("fullscreen", "fog");
    GLuint water = sb_shader_get("water", "water"), part = sb_shader_get("particle", "particle");
    if (!geom || !shadow || !ssao || !light || !post || !fog || !water || !part) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, win_w, win_h);
        glClearColor(1, 0, 1, 1); /* magenta: a shader failed to build, see the log */
        glClear(GL_COLOR_BUFFER_BIT);
        sb_overlay_draw(win_w, win_h);
        return;
    }

    if (n) { /* XR: the overlay becomes a texture shown on a panel in the world */
        if (!R.panel_fbo) {
            R.panel = make_tex(GL_RGBA8, PANEL_W, PANEL_H, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR);
            R.panel_fbo = make_fbo(1, &R.panel, 0);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, R.panel_fbo);
        glViewport(0, 0, PANEL_W, PANEL_H);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
        sb_overlay_draw(PANEL_W, PANEL_H);
    }

    /* 1. sun shadow map, shared by the eyes */
    glBindFramebuffer(GL_FRAMEBUFFER, R.shadow_fbo);
    glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);
    glUseProgram(shadow);
    u_mat(shadow, "u_viewproj", R.shadow_vp);
    draw_scene(shadow);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_DEPTH_TEST);

    for (int i = 0; i < (n ? n : 1); i++) draw_view(&eyes[i]);
    if (!n) sb_overlay_draw(win_w, win_h);
    glDepthMask(GL_TRUE);
    glBindVertexArray(0);
}

/* Draws the scene for one eye: geometry, lighting, water, fog, particles, then post into its viewport. */
static void draw_view(const r_eye *e) {
    sb_view *v = &R.view;
    int lw = R.lw, lh = R.lh;
    set_eye(e);
    GLuint geom = sb_shader_get("geom", "geom"), ssao = sb_shader_get("fullscreen", "ssao");
    GLuint light = sb_shader_get("fullscreen", "light"), post = sb_shader_get("fullscreen", "post");
    GLuint fog = sb_shader_get("fullscreen", "fog"), water = sb_shader_get("water", "water");
    GLuint part = sb_shader_get("particle", "particle");

    /* 2. geometry buffer */
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glBindFramebuffer(GL_FRAMEBUFFER, R.gbuf_fbo);
    glViewport(0, 0, lw, lh);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glUseProgram(geom);
    u_mat(geom, "u_viewproj", R.viewproj);
    draw_scene(geom);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    /* 3. ambient occlusion (skipped on low quality) */
    glBindFramebuffer(GL_FRAMEBUFFER, R.ssao_fbo);
    if (v->quality > 0) {
        glUseProgram(ssao);
        u_tex(ssao, "u_depth", 0, R.depth);
        u_tex(ssao, "u_normal", 1, R.normal);
        u_mat(ssao, "u_viewproj", R.viewproj);
        u_mat(ssao, "u_inv_viewproj", R.inv_viewproj);
        fullscreen();
    } else {
        glClearColor(1, 1, 1, 1);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    /* 4. lighting into HDR */
    glBindFramebuffer(GL_FRAMEBUFFER, R.hdr_fbo);
    glUseProgram(light);
    u_tex(light, "u_albedo", 0, R.albedo);
    u_tex(light, "u_normal", 1, R.normal);
    u_tex(light, "u_emissive", 2, R.emissive);
    u_tex(light, "u_depth", 3, R.depth);
    u_tex(light, "u_ssao", 4, R.ssao);
    u_lights(light);
    fullscreen();

    /* 5. water, depth-tested against a copy of the scene depth so it can read R.depth */
    glBindFramebuffer(GL_READ_FRAMEBUFFER, R.gbuf_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, R.fwd_fbo);
    glBlitFramebuffer(0, 0, lw, lh, 0, 0, lw, lh, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, R.fwd_fbo);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); /* premultiplied alpha */
    if (v->water) {
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glUseProgram(water);
        u_lights(water);
        u_tex(water, "u_depth", 3, R.depth);
        u_mat(water, "u_viewproj", R.viewproj);
        u_f(water, "u_level", v->water_level);
        glUniform4f(glGetUniformLocation(water, "u_water"), v->water_color[0], v->water_color[1], v->water_color[2], v->water_clarity);
        glUniform2f(glGetUniformLocation(water, "u_low"), (float)lw, (float)lh);
        glBindVertexArray(R.empty_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        R.stats.draws++;
    }

    /* 6. volumetric fog up to the nearest surface, water included */
    glBindFramebuffer(GL_FRAMEBUFFER, R.hdr_fbo);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glBlendFunc(GL_ONE, GL_SRC_ALPHA);
    glUseProgram(fog);
    u_lights(fog);
    u_tex(fog, "u_depth", 3, R.fwd_depth);
    u_f(fog, "u_fog_noise", v->fog_noise);
    glUniform1i(glGetUniformLocation(fog, "u_steps"), 6 << SDL_clamp(v->quality, 0, 2));
    fullscreen();

    /* 7. particles, back to front, soft where they meet the scene */
    static float pdata[SB_MAX_PARTICLES * SB_PARTICLE_FLOATS];
    sb_vec3 right = sb_v3(R.view_m.m[0], R.view_m.m[4], R.view_m.m[8]), up = sb_v3(R.view_m.m[1], R.view_m.m[5], R.view_m.m[9]);
    int np = sb_particles_build(R.eye, sb_v3_cross(up, right), pdata, SB_MAX_PARTICLES);
    if (np) {
        glBindFramebuffer(GL_FRAMEBUFFER, R.fwd_fbo);
        glEnable(GL_DEPTH_TEST);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(part);
        u_lights(part);
        u_tex(part, "u_depth", 3, R.depth);
        u_mat(part, "u_viewproj", R.viewproj);
        u_vec3(part, "u_cam_right", right);
        u_vec3(part, "u_cam_up", up);
        glUniform2f(glGetUniformLocation(part, "u_low"), (float)lw, (float)lh);
        glBindVertexArray(R.part_vao);
        glBindBuffer(GL_ARRAY_BUFFER, R.part_vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(sizeof(float) * SB_PARTICLE_FLOATS * (size_t)np), pdata);
        glDrawArraysInstanced(GL_TRIANGLES, 0, 6, np);
        glDisable(GL_DEPTH_TEST);
        R.stats.draws++;
        R.stats.particles = np;
    }
    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, R.hdr);
    glGenerateMipmap(GL_TEXTURE_2D);

    /* 8. bloom, tonemap, upscale to the window (or eye) with nearest filtering */
    glBindFramebuffer(GL_FRAMEBUFFER, e->fbo);
    glViewport(e->x, e->y, e->w, e->h);
    glUseProgram(post);
    u_tex(post, "u_hdr", 0, R.hdr);
    u_f(post, "u_dither", v->dither);
    u_f(post, "u_exposure", v->exposure);
    u_f(post, "u_bloom", v->bloom);
    glUniform2f(glGetUniformLocation(post, "u_low"), (float)lw, (float)lh);
    fullscreen();

    GLuint panel = sb_shader_get("panel", "panel");
    if (R.panel_fbo && R.panel_on && panel && sb_xr_active()) {
        sb_mat4 s = sb_mat4_trs(sb_v3(0, 0, 0), 0, sb_v3(R.panel_w, R.panel_w * PANEL_H / PANEL_W, 1));
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); /* the panel holds premultiplied colour */
        glUseProgram(panel);
        u_mat(panel, "u_viewproj", R.viewproj);
        u_mat(panel, "u_model", sb_mat4_mul(R.panel_m, s));
        u_tex(panel, "u_panel", 0, R.panel);
        glBindVertexArray(R.empty_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glDisable(GL_BLEND);
        R.stats.panel = 1;
    }
}

sb_vec3 sb_renderer_ray(float x, float y, int win_w, int win_h) {
    float nx = 2.0f * x / (float)win_w - 1.0f, ny = 1.0f - 2.0f * y / (float)win_h;
    sb_vec3 a = sb_mat4_mul_point(R.inv_viewproj, sb_v3(nx, ny, -1));
    sb_vec3 b = sb_mat4_mul_point(R.inv_viewproj, sb_v3(nx, ny, 1));
    return sb_v3_norm(sb_v3_sub(b, a));
}
