#include "audio/dsp.h"
#include <math.h>

float sb_noise(uint32_t *rng) {
    uint32_t x = *rng ? *rng : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *rng = x;
    return (float)x / 2147483648.0f - 1.0f;
}

static float polyblep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

float sb_osc_tick(float *phase, int wave, float freq, float pw, uint32_t *rng) {
    float t = *phase, dt = freq / SB_RATE, out;
    switch (wave) {
    case SB_WAVE_SINE: out = sinf(2.0f * SB_PI * t); break;
    case SB_WAVE_SAW: out = 2.0f * t - 1.0f - polyblep(t, dt); break;
    case SB_WAVE_SQUARE: {
        float t2 = t + 1.0f - pw;
        if (t2 >= 1.0f) t2 -= 1.0f;
        out = (t < pw ? 1.0f : -1.0f) + polyblep(t, dt) - polyblep(t2, dt);
        break;
    }
    case SB_WAVE_TRI: out = 4.0f * fabsf(t - 0.5f) - 1.0f; break;
    case SB_WAVE_NOISE: out = sb_noise(rng); break;
    default: out = 0.0f; break;
    }
    t += dt;
    *phase = t - floorf(t);
    return out;
}

void sb_svf_set(sb_svf *f, float cutoff, float res) {
    if (cutoff < 20.0f) cutoff = 20.0f;
    if (cutoff > SB_RATE * 0.45f) cutoff = SB_RATE * 0.45f;
    if (res < 0.0f) res = 0.0f;
    if (res > 0.98f) res = 0.98f;
    float g = tanf(SB_PI * cutoff / SB_RATE);
    f->k = 2.0f - 2.0f * res;
    f->a1 = 1.0f / (1.0f + g * (g + f->k));
    f->a2 = g * f->a1;
    f->a3 = g * f->a2;
}

float sb_svf_tick(sb_svf *f, int mode, float in) {
    float v3 = in - f->ic2;
    float v1 = f->a1 * f->ic1 + f->a2 * v3;
    float v2 = f->ic2 + f->a2 * f->ic1 + f->a3 * v3;
    f->ic1 = 2.0f * v1 - f->ic1;
    f->ic2 = 2.0f * v2 - f->ic2;
    switch (mode) {
    case SB_FILTER_LP: return v2;
    case SB_FILTER_HP: return in - f->k * v1 - v2;
    case SB_FILTER_BP: return v1;
    case SB_FILTER_NOTCH: return in - f->k * v1;
    default: return in;
    }
}

void sb_env_gate(sb_env *e, bool on, float release) {
    if (on) {
        e->stage = SB_ENV_ATTACK;
    } else if (e->stage != SB_ENV_IDLE) {
        e->stage = SB_ENV_RELEASE;
        e->release_step = e->level / (fmaxf(release, 0.001f) * SB_RATE);
    }
}

float sb_env_tick(sb_env *e, float a, float d, float s) {
    switch (e->stage) {
    case SB_ENV_ATTACK:
        e->level += 1.0f / (fmaxf(a, 0.0005f) * SB_RATE);
        if (e->level >= 1.0f) { e->level = 1.0f; e->stage = SB_ENV_DECAY; }
        break;
    case SB_ENV_DECAY:
        e->level -= (1.0f - s) / (fmaxf(d, 0.001f) * SB_RATE);
        if (e->level <= s) { e->level = s; e->stage = SB_ENV_SUSTAIN; }
        break;
    case SB_ENV_RELEASE:
        e->level -= e->release_step;
        if (e->level <= 0.0f) { e->level = 0.0f; e->stage = SB_ENV_IDLE; }
        break;
    default: /* idle and sustain hold their level */
        break;
    }
    return e->level;
}

void sb_delay_tick(sb_delay *d, float *l, float *r, float time_s, float feedback, float mix) {
    int len = (int)(time_s * SB_RATE);
    if (len < 1) len = 1;
    if (len >= SB_DELAY_MAX) len = SB_DELAY_MAX - 1;
    int rp = d->pos - len;
    if (rp < 0) rp += SB_DELAY_MAX;
    float dl = d->buf[0][rp], dr = d->buf[1][rp];
    /* ping-pong: each channel feeds the other */
    d->buf[0][d->pos] = *l + dr * feedback;
    d->buf[1][d->pos] = *r + dl * feedback;
    d->pos = (d->pos + 1) % SB_DELAY_MAX;
    *l += dl * mix;
    *r += dr * mix;
}

void sb_reverb_init(sb_reverb *r, float size) {
    static const int base[4] = { 1116, 1356, 1491, 1617 };
    if (size < 0.1f) size = 0.1f;
    if (size > 2.4f) size = 2.4f;
    for (int i = 0; i < 4; i++) {
        r->len[i] = (int)(base[i] * size);
        r->damp[i] = 0.0f;
        for (int j = 0; j < SB_REVERB_LINE; j++) r->line[i][j] = 0.0f;
    }
    r->pos = 0;
}

void sb_reverb_tick(sb_reverb *r, float in_l, float in_r, float *out_l, float *out_r, float decay, float damping) {
    float x[4];
    for (int i = 0; i < 4; i++) {
        int rp = r->pos - r->len[i];
        if (rp < 0) rp += SB_REVERB_LINE;
        r->damp[i] += (r->line[i][rp] - r->damp[i]) * (1.0f - damping);
        x[i] = r->damp[i];
    }
    /* Hadamard 4x4, scaled to stay energy-preserving */
    float h0 = 0.5f * (x[0] + x[1] + x[2] + x[3]);
    float h1 = 0.5f * (x[0] - x[1] + x[2] - x[3]);
    float h2 = 0.5f * (x[0] + x[1] - x[2] - x[3]);
    float h3 = 0.5f * (x[0] - x[1] - x[2] + x[3]);
    r->line[0][r->pos] = in_l + h0 * decay;
    r->line[1][r->pos] = in_r + h1 * decay;
    r->line[2][r->pos] = in_l + h2 * decay;
    r->line[3][r->pos] = in_r + h3 * decay;
    r->pos = (r->pos + 1) % SB_REVERB_LINE;
    *out_l = 0.5f * (x[0] + x[2]);
    *out_r = 0.5f * (x[1] + x[3]);
}

float sb_limiter_tick(sb_limiter *l, float x) {
    float a = fabsf(x);
    l->env = a > l->env ? a : l->env * 0.9995f + a * 0.0005f;
    float g = l->env > 0.9f ? 0.9f / l->env : 1.0f;
    return tanhf(x * g * 1.1f) / tanhf(1.1f);
}

float sb_drive(float x, float amount) {
    if (amount <= 0.0f) return x;
    float k = 1.0f + amount * 20.0f;
    return tanhf(x * k) / tanhf(k);
}

float sb_crush(float x, float bits) {
    if (bits < 1.0f) return x;
    float steps = powf(2.0f, bits - 1.0f);
    return roundf(x * steps) / steps;
}

float sb_note_hz(float note) { return 440.0f * powf(2.0f, (note - 69.0f) / 12.0f); }

void sb_fft(float *re, float *im, int n) {
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            float t = re[i]; re[i] = re[j]; re[j] = t;
            t = im[i]; im[i] = im[j]; im[j] = t;
        }
    }
    for (int len = 2; len <= n; len <<= 1) {
        float ang = -2.0f * SB_PI / (float)len;
        float wr = cosf(ang), wi = sinf(ang);
        for (int i = 0; i < n; i += len) {
            float cr = 1.0f, ci = 0.0f;
            for (int k = 0; k < len / 2; k++) {
                int a = i + k, b = a + len / 2;
                float tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr;
                re[b] = re[a] - tr; im[b] = im[a] - ti;
                re[a] += tr; im[a] += ti;
                float ncr = cr * wr - ci * wi;
                ci = cr * wi + ci * wr;
                cr = ncr;
            }
        }
    }
}
