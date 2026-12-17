#include "utest.h"
#include "render/particles.h"

UTEST(particles, emit_move_and_die) {
    sb_particles_reset();
    ASSERT_TRUE(sb_particles_get(0) == NULL);
    int id = sb_particles_emitter();
    sb_emitter *e = sb_particles_get(id);
    e->rate = 100; e->life = 0.5f; e->life_spread = 0;
    e->vel[1] = 2; e->accel[1] = -1; e->drag = 0.5f; e->turbulence = 0.1f;
    e->pos[2] = -5;
    for (int i = 0; i < 30; i++) sb_particles_update(1.0f / 60.0f); /* 0.5 s */
    ASSERT_NEAR(49, sb_particles_count(), 1); /* rate * time */
    static float buf[SB_MAX_PARTICLES * SB_PARTICLE_FLOATS];
    int n = sb_particles_build(sb_v3(0, 0, 0), sb_v3(0, 0, -1), buf, SB_MAX_PARTICLES);
    ASSERT_EQ(sb_particles_count(), n);
    ASSERT_GT(buf[1], 0.0f);                 /* rose */
    ASSERT_TRUE(buf[10] >= 0.0f && buf[10] < 1.0f); /* normalized age */
    ASSERT_EQ(0, sb_particles_build(sb_v3(0, 0, -10), sb_v3(0, 0, -1), buf, SB_MAX_PARTICLES)); /* all behind */
    ASSERT_EQ(5, sb_particles_build(sb_v3(0, 0, 0), sb_v3(0, 0, -1), buf, 5));
    sb_particles_free(id);
    ASSERT_TRUE(sb_particles_get(id) == NULL);
    for (int i = 0; i < 40; i++) sb_particles_update(1.0f / 60.0f);
    ASSERT_EQ(0, sb_particles_count()); /* freed emitter: particles fade out, none spawn */
}

UTEST(particles, sorted_back_to_front) {
    sb_particles_reset();
    int id = sb_particles_emitter();
    sb_emitter *e = sb_particles_get(id);
    e->active = false;
    e->spread[2] = 10; e->pos[2] = -20; e->life = 5;
    sb_particles_burst(id, 50);
    sb_particles_burst(99, 50); /* invalid: ignored */
    ASSERT_EQ(50, sb_particles_count());
    sb_particles_update(0.01f);
    static float buf[50 * SB_PARTICLE_FLOATS];
    int n = sb_particles_build(sb_v3(0, 0, 0), sb_v3(0, 0, -1), buf, 50);
    ASSERT_EQ(50, n);
    for (int i = 1; i < n; i++) ASSERT_GE(buf[i * SB_PARTICLE_FLOATS + 2], buf[(i - 1) * SB_PARTICLE_FLOATS + 2]); /* far (-z) first */
}

UTEST(particles, limits) {
    sb_particles_reset();
    int last = 0;
    for (int i = 0; i < SB_MAX_EMITTERS; i++) last = sb_particles_emitter();
    ASSERT_EQ(SB_MAX_EMITTERS, last);
    ASSERT_EQ(0, sb_particles_emitter());
    sb_particles_burst(1, SB_MAX_PARTICLES + 10);
    ASSERT_EQ(SB_MAX_PARTICLES, sb_particles_count());
    sb_particles_reset();
}
