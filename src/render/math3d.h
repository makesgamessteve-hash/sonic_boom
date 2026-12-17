#ifndef SB_MATH3D_H
#define SB_MATH3D_H
/* Column-major 4x4 matrices (OpenGL layout) and small vector helpers. */
#include <math.h>

typedef struct { float x, y, z; } sb_vec3;
typedef struct { float m[16]; } sb_mat4;

static inline sb_vec3 sb_v3(float x, float y, float z) { return (sb_vec3){ x, y, z }; }
static inline sb_vec3 sb_v3_add(sb_vec3 a, sb_vec3 b) { return sb_v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline sb_vec3 sb_v3_sub(sb_vec3 a, sb_vec3 b) { return sb_v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline sb_vec3 sb_v3_scale(sb_vec3 a, float s) { return sb_v3(a.x * s, a.y * s, a.z * s); }
static inline float sb_v3_dot(sb_vec3 a, sb_vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline sb_vec3 sb_v3_cross(sb_vec3 a, sb_vec3 b) {
    return sb_v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline sb_vec3 sb_v3_norm(sb_vec3 a) {
    float l = sqrtf(sb_v3_dot(a, a));
    return l > 0 ? sb_v3_scale(a, 1.0f / l) : a;
}

sb_mat4 sb_mat4_identity(void);
sb_mat4 sb_mat4_mul(sb_mat4 a, sb_mat4 b);
sb_mat4 sb_mat4_perspective(float fov_y_rad, float aspect, float znear, float zfar);
sb_mat4 sb_mat4_ortho(float l, float r, float b, float t, float n, float f);
sb_mat4 sb_mat4_look_at(sb_vec3 eye, sb_vec3 target, sb_vec3 up);
/* translate * rotate_y(yaw) * scale */
sb_mat4 sb_mat4_trs(sb_vec3 pos, float yaw, sb_vec3 scale);
sb_mat4 sb_mat4_inverse(sb_mat4 a);
sb_vec3 sb_mat4_mul_point(sb_mat4 a, sb_vec3 p); /* with perspective divide */
/* Forward vector for a first-person camera: yaw 0 looks down -Z, positive yaw turns right. */
sb_vec3 sb_forward(float yaw, float pitch);

#endif
