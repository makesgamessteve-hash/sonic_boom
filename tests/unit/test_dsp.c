#include "utest.h"
#include "audio/dsp.h"
#include <math.h>
#include <stdlib.h>

static float rms_of(const float *x, int n) {
    double a = 0;
    for (int i = 0; i < n; i++) a += x[i] * x[i];
    return (float)sqrt(a / n);
}

UTEST(dsp, oscillators) {
    float ph = 0;
    uint32_t rng = 0;
    int crossings = 0;
    float prev = sb_osc_tick(&ph, SB_WAVE_SINE, 1000, 0.5f, &rng);
    for (int i = 1; i < SB_RATE; i++) {
        float s = sb_osc_tick(&ph, SB_WAVE_SINE, 1000, 0.5f, &rng);
        if ((prev < 0) != (s < 0)) crossings++;
        prev = s;
    }
    ASSERT_NEAR(2000, crossings, 4);
    for (int w = SB_WAVE_SAW; w <= SB_WAVE_NOISE; w++) {
        float lo = 0, hi = 0, mean = 0;
        ph = 0;
        for (int i = 0; i < SB_RATE / 10; i++) {
            float s = sb_osc_tick(&ph, w, 220, 0.25f, &rng);
            lo = fminf(lo, s); hi = fmaxf(hi, s); mean += s;
        }
        ASSERT_LT(hi, 1.3f);
        ASSERT_GT(lo, -1.3f);
        ASSERT_GT(hi - lo, 1.5f);
        if (w == SB_WAVE_SQUARE) ASSERT_NEAR(-0.5f, mean / (SB_RATE / 10), 0.05f);
    }
    ASSERT_EQ(0.0f, sb_osc_tick(&ph, SB_WAVE_OFF, 220, 0.5f, &rng));
    ASSERT_NEAR(440.0f, sb_note_hz(69), 0.01f);
    ASSERT_NEAR(880.0f, sb_note_hz(81), 0.01f);
}

UTEST(dsp, filters) {
    static float hiw[4800], low[4800], out[4800];
    float p1 = 0, p2 = 0;
    uint32_t rng = 1;
    for (int i = 0; i < 4800; i++) {
        hiw[i] = sb_osc_tick(&p1, SB_WAVE_SINE, 6000, 0.5f, &rng);
        low[i] = sb_osc_tick(&p2, SB_WAVE_SINE, 100, 0.5f, &rng);
    }
    struct { int mode; const float *in; float min_ratio, max_ratio; } cases[] = {
        { SB_FILTER_LP, hiw, 0, 0.05f }, { SB_FILTER_LP, low, 0.9f, 1.1f },
        { SB_FILTER_HP, low, 0, 0.05f }, { SB_FILTER_HP, hiw, 0.9f, 1.1f },
        { SB_FILTER_BP, hiw, 0, 0.2f }, { SB_FILTER_NOTCH, low, 0.8f, 1.1f },
        { SB_FILTER_OFF, hiw, 0.99f, 1.01f },
    };
    for (size_t c = 0; c < sizeof cases / sizeof cases[0]; c++) {
        sb_svf f = { 0 };
        sb_svf_set(&f, cases[c].mode == SB_FILTER_LP ? 300 : cases[c].mode == SB_FILTER_HP ? 2000 : 800, 0.1f);
        for (int i = 0; i < 4800; i++) out[i] = sb_svf_tick(&f, cases[c].mode, cases[c].in[i]);
        float ratio = rms_of(out + 2400, 2400) / rms_of(cases[c].in + 2400, 2400);
        ASSERT_GE(ratio, cases[c].min_ratio);
        ASSERT_LE(ratio, cases[c].max_ratio);
    }
    sb_svf f = { 0 };
    sb_svf_set(&f, 1, -1);      /* clamped to 20 Hz, res 0 */
    ASSERT_NEAR(2.0f, f.k, 1e-6f);
    sb_svf_set(&f, 99999, 2);   /* clamped to 0.45 * rate, res 0.98 */
    ASSERT_NEAR(0.04f, f.k, 1e-5f);
}

UTEST(dsp, envelope) {
    sb_env e = { 0 };
    sb_env_gate(&e, false, 0.1f); /* release while idle does nothing */
    ASSERT_EQ(SB_ENV_IDLE, e.stage);
    ASSERT_EQ(0.0f, sb_env_tick(&e, 0.01f, 0.01f, 0.5f));
    sb_env_gate(&e, true, 0.1f);
    for (int i = 0; i < 485; i++) sb_env_tick(&e, 0.01f, 0.01f, 0.5f);
    ASSERT_EQ(SB_ENV_DECAY, e.stage);
    for (int i = 0; i < 485; i++) sb_env_tick(&e, 0.01f, 0.01f, 0.5f);
    ASSERT_EQ(SB_ENV_SUSTAIN, e.stage);
    ASSERT_NEAR(0.5f, e.level, 1e-5f);
    sb_env_gate(&e, false, 0.01f);
    for (int i = 0; i < 485; i++) sb_env_tick(&e, 0.01f, 0.01f, 0.5f);
    ASSERT_EQ(SB_ENV_IDLE, e.stage);
    ASSERT_EQ(0.0f, e.level);
}

UTEST(dsp, delay_and_reverb) {
    sb_delay *d = calloc(1, sizeof *d);
    float first_echo = -1;
    for (int i = 0; i < 2000; i++) {
        float l = i == 0 ? 1.0f : 0.0f, r = 0;
        sb_delay_tick(d, &l, &r, 0.01f, 0.5f, 1.0f);
        if (i > 0 && first_echo < 0 && (l != 0 || r != 0)) first_echo = (float)i;
    }
    ASSERT_EQ(480.0f, first_echo);
    float l = 0, r = 0;
    sb_delay_tick(d, &l, &r, 0.0f, 0, 0);   /* clamps to 1 sample */
    sb_delay_tick(d, &l, &r, 10.0f, 0, 0);  /* clamps to max */
    free(d);

    sb_reverb *rv = calloc(1, sizeof *rv);
    sb_reverb_init(rv, 0.0f);
    sb_reverb_init(rv, 9.0f);
    sb_reverb_init(rv, 1.0f);
    float energy_early = 0, energy_late = 0, peak = 0;
    for (int i = 0; i < SB_RATE; i++) {
        float ol, orr;
        sb_reverb_tick(rv, i == 0 ? 1.0f : 0, i == 0 ? 1.0f : 0, &ol, &orr, 0.8f, 0.3f);
        float e = ol * ol + orr * orr;
        if (i < SB_RATE / 4) energy_early += e; else if (i > SB_RATE * 3 / 4) energy_late += e;
        peak = fmaxf(peak, fabsf(ol));
    }
    ASSERT_GT(energy_early, 0.0f);
    ASSERT_LT(energy_late, energy_early * 0.1f);
    ASSERT_LT(peak, 1.0f);
    free(rv);
}

UTEST(dsp, dynamics) {
    sb_limiter lim = { 0 };
    float m = 0;
    for (int i = 0; i < 1000; i++) m = fmaxf(m, fabsf(sb_limiter_tick(&lim, i % 2 ? 5.0f : -5.0f)));
    ASSERT_LE(m, 1.0f);
    ASSERT_EQ(0.3f, sb_drive(0.3f, 0));
    ASSERT_GT(sb_drive(0.3f, 1), 0.9f);
    ASSERT_EQ(0.3f, sb_crush(0.3f, 0));
    ASSERT_EQ(0.5f, sb_crush(0.3f, 2));
    uint32_t rng = 0;
    float n = sb_noise(&rng);
    ASSERT_TRUE(n >= -1.0f && n <= 1.0f);
    ASSERT_NE(0u, rng);
}

UTEST(dsp, fft) {
    static float re[256], im[256];
    for (int i = 0; i < 256; i++) { re[i] = sinf(2 * SB_PI * 16 * i / 256); im[i] = 0; }
    sb_fft(re, im, 256);
    int best = 0;
    for (int k = 1; k < 128; k++)
        if (re[k] * re[k] + im[k] * im[k] > re[best] * re[best] + im[best] * im[best]) best = k;
    ASSERT_EQ(16, best);
}
