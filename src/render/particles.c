#include "render/particles.h"
#include <SDL3/SDL.h>

typedef struct { float pos[3], vel[3], age, life, seed; int emitter; } particle;

static sb_emitter emitters[SB_MAX_EMITTERS];
static particle parts[SB_MAX_PARTICLES];
static int nparts;
static uint32_t rng = 0x12345678u;

static float rnd(void) { /* xorshift32, 0..1; fixed seed keeps tests deterministic */
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (float)(rng >> 8) / 16777216.0f;
}
static float rnd2(void) { return rnd() * 2.0f - 1.0f; }

void sb_particles_reset(void) {
    SDL_zeroa(emitters);
    nparts = 0;
    rng = 0x12345678u;
}

int sb_particles_emitter(void) {
    for (int i = 0; i < SB_MAX_EMITTERS; i++) {
        if (emitters[i].used) continue;
        emitters[i] = (sb_emitter){
            .used = true, .active = true, .rate = 20, .life = 1, .size0 = 0.2f, .size1 = 0.2f,
            .color0 = { 1, 1, 1, 1 }, .color1 = { 1, 1, 1, 0 },
        };
        return i + 1;
    }
    return 0;
}

sb_emitter *sb_particles_get(int id) {
    return id > 0 && id <= SB_MAX_EMITTERS && emitters[id - 1].used ? &emitters[id - 1] : NULL;
}

void sb_particles_free(int id) {
    sb_emitter *e = sb_particles_get(id);
    if (e) e->used = e->active = false;
}

static void spawn(int ei) {
    if (nparts == SB_MAX_PARTICLES) return;
    const sb_emitter *e = &emitters[ei];
    particle *p = &parts[nparts++];
    for (int k = 0; k < 3; k++) {
        p->pos[k] = e->pos[k] + rnd2() * e->spread[k];
        p->vel[k] = e->vel[k] + rnd2() * e->vel_spread;
    }
    p->age = 0;
    p->life = SDL_max(0.05f, e->life + rnd2() * e->life_spread);
    p->seed = rnd();
    p->emitter = ei;
}

void sb_particles_burst(int id, int n) {
    if (!sb_particles_get(id)) return;
    for (int i = 0; i < n; i++) spawn(id - 1);
}

void sb_particles_update(float dt) {
    for (int i = 0; i < nparts;) {
        particle *p = &parts[i];
        const sb_emitter *e = &emitters[p->emitter];
        p->age += dt;
        if (p->age >= p->life) { parts[i] = parts[--nparts]; continue; }
        float damp = 1.0f / (1.0f + e->drag * dt);
        for (int k = 0; k < 3; k++) {
            p->vel[k] = (p->vel[k] + (e->accel[k] + rnd2() * e->turbulence) * dt) * damp;
            p->pos[k] += p->vel[k] * dt;
        }
        i++;
    }
    for (int i = 0; i < SB_MAX_EMITTERS; i++) {
        sb_emitter *e = &emitters[i];
        if (!e->active) continue;
        e->acc += e->rate * dt;
        for (; e->acc >= 1.0f; e->acc -= 1.0f) spawn(i);
    }
}

int sb_particles_count(void) { return nparts; }

typedef struct { float key; int index; } sort_item;

static int far_first(const void *a, const void *b) {
    float d = ((const sort_item *)b)->key - ((const sort_item *)a)->key;
    return (d > 0) - (d < 0);
}

int sb_particles_build(sb_vec3 cam, sb_vec3 fwd, float *out, int max) {
    static sort_item order[SB_MAX_PARTICLES];
    int n = 0;
    for (int i = 0; i < nparts; i++) {
        sb_vec3 d = sb_v3_sub(sb_v3(parts[i].pos[0], parts[i].pos[1], parts[i].pos[2]), cam);
        float key = sb_v3_dot(d, fwd);
        if (key > 0.05f) order[n++] = (sort_item){ key, i }; /* behind the camera: skip */
    }
    SDL_qsort(order, (size_t)n, sizeof order[0], far_first);
    n = SDL_min(n, max);
    for (int j = 0; j < n; j++) {
        const particle *p = &parts[order[j].index];
        const sb_emitter *e = &emitters[p->emitter];
        float t = p->age / p->life, *o = out + j * SB_PARTICLE_FLOATS;
        o[0] = p->pos[0]; o[1] = p->pos[1]; o[2] = p->pos[2];
        o[3] = e->size0 + (e->size1 - e->size0) * t;
        for (int k = 0; k < 4; k++) o[4 + k] = e->color0[k] + (e->color1[k] - e->color0[k]) * t;
        o[8] = e->emissive; o[9] = p->seed; o[10] = t; o[11] = 0;
    }
    return n;
}
