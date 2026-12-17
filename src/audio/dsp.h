#ifndef SB_DSP_H
#define SB_DSP_H
/* Small, allocation-free DSP building blocks. All run at SB_RATE. */
#include <stdint.h>
#include <stdbool.h>

#define SB_RATE 48000
#define SB_PI 3.14159265358979323846f

enum { SB_WAVE_OFF, SB_WAVE_SINE, SB_WAVE_SAW, SB_WAVE_SQUARE, SB_WAVE_TRI, SB_WAVE_NOISE };
enum { SB_FILTER_OFF, SB_FILTER_LP, SB_FILTER_HP, SB_FILTER_BP, SB_FILTER_NOTCH };

/* Oscillator: phase in [0,1). Band-limited saw/square via PolyBLEP. */
float sb_osc_tick(float *phase, int wave, float freq, float pw, uint32_t *rng);
float sb_noise(uint32_t *rng);

/* State-variable filter (trapezoidal). Coefficients are set at control rate. */
typedef struct { float ic1, ic2, a1, a2, a3, k; } sb_svf;
void sb_svf_set(sb_svf *f, float cutoff_hz, float resonance);
float sb_svf_tick(sb_svf *f, int mode, float in);

/* ADSR envelope; times in seconds, sustain 0..1. */
enum { SB_ENV_IDLE, SB_ENV_ATTACK, SB_ENV_DECAY, SB_ENV_SUSTAIN, SB_ENV_RELEASE };
typedef struct { int stage; float level, release_step; } sb_env;
void sb_env_gate(sb_env *e, bool on, float release);
float sb_env_tick(sb_env *e, float a, float d, float s);

/* Fixed-size stereo delay line (max 2 s) with feedback, used for echoes. */
#define SB_DELAY_MAX (SB_RATE * 2)
typedef struct { float buf[2][SB_DELAY_MAX]; int pos; } sb_delay;
void sb_delay_tick(sb_delay *d, float *l, float *r, float time_s, float feedback, float mix);

/* Feedback delay network reverb (4 lines, Hadamard mixing). */
#define SB_REVERB_LINE 4096
typedef struct { float line[4][SB_REVERB_LINE]; int len[4], pos; float damp[4]; } sb_reverb;
void sb_reverb_init(sb_reverb *r, float size);
void sb_reverb_tick(sb_reverb *r, float in_l, float in_r, float *out_l, float *out_r, float decay, float damping);

/* Peak limiter with soft knee; keeps |out| <= 1. */
typedef struct { float env; } sb_limiter;
float sb_limiter_tick(sb_limiter *l, float x);

float sb_drive(float x, float amount);
float sb_crush(float x, float bits);
float sb_note_hz(float midi_note);

/* In-place radix-2 FFT of n complex values (n power of two). */
void sb_fft(float *re, float *im, int n);

#endif
