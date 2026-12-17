#ifndef SB_PARTICLES_H
#define SB_PARTICLES_H
/* CPU particle simulation for fire, smoke and sparks. Rendering lives in renderer.c. */
#include <stdbool.h>
#include "render/math3d.h"

#define SB_MAX_EMITTERS 64
#define SB_MAX_PARTICLES 4096
#define SB_PARTICLE_FLOATS 12 /* per instance: pos.xyz size, rgba, emissive seed lit pad */

typedef struct {
    bool used, active;
    float pos[3], spread[3];   /* spawn box centre and half extents */
    float vel[3], vel_spread;  /* initial velocity and random variation per axis */
    float accel[3];            /* gravity (negative y) or buoyancy (positive y) */
    float drag, turbulence;    /* velocity damping per second, random acceleration */
    float rate;                /* particles per second */
    float life, life_spread;   /* seconds */
    float size0, size1;        /* size at birth and death, metres */
    float color0[4], color1[4];/* linear rgb + opacity at birth and death */
    float emissive;            /* > 0: glows additively; 0: lit by sun, sky and lights */
    float acc;                 /* fractional particles not yet spawned */
} sb_emitter;

void sb_particles_reset(void);
int sb_particles_emitter(void);         /* new active emitter with defaults, 0 when full */
sb_emitter *sb_particles_get(int id);   /* NULL for invalid ids */
void sb_particles_free(int id);         /* its live particles fade out normally */
void sb_particles_burst(int id, int n);
void sb_particles_update(float dt);
int sb_particles_count(void);
/* Writes live particles back to front for the camera, SB_PARTICLE_FLOATS each; returns the count. */
int sb_particles_build(sb_vec3 cam, sb_vec3 fwd, float *out, int max);

#endif
