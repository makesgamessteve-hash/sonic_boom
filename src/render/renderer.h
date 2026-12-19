#ifndef SB_RENDERER_H
#define SB_RENDERER_H
/* Deferred renderer at a low internal resolution, upscaled with nearest filtering. */
#include <stdbool.h>
#include "render/math3d.h"
#include "render/mesh.h"

#define SB_MAX_LIGHTS 32

typedef struct {
    sb_vec3 cam_pos;
    float yaw, pitch, fov;          /* radians */
    sb_vec3 sun_dir;                /* points towards the sun */
    sb_vec3 sun_color, sky, ground; /* linear HDR colors */
    float fog_color[3], fog_density, fog_height, fog_noise;
    bool water;                     /* infinite water plane at water_level */
    float water_level, water_color[3], water_clarity;
    float time;                     /* seconds; advances by itself, scripts may set it */
    int low_height;                 /* internal resolution height; width follows the window aspect */
    float dither;                   /* 0..1 ordered dithering strength */
    float exposure, bloom;
    int quality;                    /* 0 low, 1 medium, 2 high: fog steps and ambient occlusion */
} sb_view;

typedef struct { int draws, triangles, lights, particles, width, height, eyes, panel; } sb_render_stats;

bool sb_renderer_init(void);
void sb_renderer_shutdown(void);
sb_view *sb_renderer_view(void);

/* Advances particles and time by dt, then renders the scene into the window's default framebuffer. */
void sb_renderer_frame(int win_w, int win_h, float dt);
sb_render_stats sb_renderer_stats(void);

/* Scene objects; ids are > 0, 0 means failure. */
int sb_renderer_mesh(const sb_meshbuf *buf);
void sb_renderer_mesh_free(int mesh);
int sb_renderer_instance(int mesh);
bool sb_renderer_instance_set(int inst, sb_mat4 model);
bool sb_renderer_instance_tint(int inst, float r, float g, float b, float emissive);
bool sb_renderer_instance_visible(int inst, bool visible);
void sb_renderer_instance_free(int inst);
int sb_renderer_light(void);
bool sb_renderer_light_set(int light, sb_vec3 pos, sb_vec3 color, float radius);
void sb_renderer_light_free(int light);

/* XR: shows the 2D overlay on a panel in the world (centre and axes in m, facing +z), width metres
   wide; NULL hides it. */
void sb_renderer_panel(const sb_mat4 *m, float width);
/* Size of the 2D overlay in pixels: the window, or the panel during an XR session. */
void sb_renderer_overlay_size(int win_w, int win_h, int *w, int *h);

/* World-space ray through a window pixel (for picking). */
sb_vec3 sb_renderer_ray(float x, float y, int win_w, int win_h);

void sb_renderer_register_api(void);
void sb_renderer_register_test_api(void);
bool sb_renderer_screenshot(const char *path);

#endif
