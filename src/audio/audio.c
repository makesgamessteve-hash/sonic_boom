#include "audio/audio.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stddef.h>

#define CHUNK 256      /* frames rendered per inner pass */
#define CONTROL 16     /* samples between pitch/filter coefficient updates */
#define SCOPE 2048     /* master history kept for spectrum analysis */
#define MAX_TRIG 64

typedef struct {
    bool active;
    float note, target, vel;
    int gate;          /* samples until note-off; 0 = released or held by a manual release */
    int ctrl;          /* samples until next control-rate update */
    float phase[3], lfo_phase, hz[3];
    double spos, sstep;
    float t;           /* seconds since note-on, for the pitch envelope */
    sb_svf svf;
    sb_env amp, fenv;
    unsigned age;
} sb_voice;

typedef struct {
    bool used, muted, pending, mute_pending, mute_next;
    double pending_at, mute_at;
    sb_instr in;
    sb_voice v[SB_MAX_VOICES];
    sb_event ev[2][SB_MAX_EVENTS];
    int count[2], cur;
    double length[2];
    sb_delay *delay;
    float rms;
    uint32_t rng;
    unsigned ages;
} sb_track;

typedef struct { int off; float note, vel, dur; } sb_trig;
typedef struct { int track; float note, vel, dur; } sb_now;

static struct {
    SDL_AudioStream *stream;
    sb_track tracks[SB_MAX_TRACKS];
    float bpm, gain, rev_decay, rev_damp;
    double beat;
    bool playing;
    sb_reverb reverb;
    sb_limiter lim[2];
    struct { float *data; int len; float rate; } samples[SB_MAX_SAMPLES];
    int sample_count;
    sb_note_log log[SB_EVENT_LOG];
    unsigned log_head;
    sb_now now[32];
    int now_count;
    float scope[SCOPE];
    int scope_pos;
    float master_rms, master_peak;
    int sections;
    double sec_start[SB_MAX_SECTIONS + 1];
    uint32_t sec_mask[SB_MAX_SECTIONS];
} A;

static void lock(void) { if (A.stream) SDL_LockAudioStream(A.stream); }
static void unlock(void) { if (A.stream) SDL_UnlockAudioStream(A.stream); }

/* --- Instruments -------------------------------------------------------- */

sb_instr sb_instr_default(void) {
    return (sb_instr){
        .wave = { SB_WAVE_SAW, SB_WAVE_OFF, SB_WAVE_OFF },
        .filter = SB_FILTER_LP,
        .level = { 1.0f, 1.0f, 1.0f },
        .pw = 0.5f, .cutoff = 8000.0f, .res = 0.1f,
        .a = 0.005f, .d = 0.2f, .s = 0.7f, .r = 0.2f,
        .fa = 0.005f, .fd = 0.3f, .fs = 0.0f, .fr = 0.3f,
        .pitch_decay = 0.05f, .lfo_rate = 4.0f,
        .gain = 0.5f, .poly = 4, .delay_time = 0.75f, .delay_fb = 0.4f,
        .sample = -1, .root = 60,
    };
}

#define P(field, lo, hi) { #field, offsetof(sb_instr, field), lo, hi }
static const struct { const char *name; size_t off; float min, max; } PARAMS[] = {
    { "detune1", offsetof(sb_instr, detune[0]), -48, 48 },
    { "detune2", offsetof(sb_instr, detune[1]), -48, 48 },
    { "detune3", offsetof(sb_instr, detune[2]), -48, 48 },
    { "level1", offsetof(sb_instr, level[0]), 0, 2 },
    { "level2", offsetof(sb_instr, level[1]), 0, 2 },
    { "level3", offsetof(sb_instr, level[2]), 0, 2 },
    P(pw, 0.05f, 0.95f), P(noise, 0, 2), P(octave, -4, 4),
    P(cutoff, 20, 20000), P(res, 0, 0.98f), P(fenv, -8, 8), P(keytrack, 0, 1),
    P(a, 0, 10), P(d, 0, 10), P(s, 0, 1), P(r, 0, 10),
    P(fa, 0, 10), P(fd, 0, 10), P(fs, 0, 1), P(fr, 0, 10),
    P(pitch_env, -48, 48), P(pitch_decay, 0.001f, 2),
    P(lfo_rate, 0, 40), P(lfo_depth, 0, 24),
    P(glide, 0, 2), P(gain, 0, 2), P(pan, -1, 1), P(poly, 1, SB_MAX_VOICES),
    P(drive, 0, 1), P(crush, 0, 16), P(delay_time, 0, 4), P(delay_fb, 0, 0.95f), P(delay_mix, 0, 1),
    P(reverb, 0, 1), P(sample, -1, SB_MAX_SAMPLES - 1), P(root, 0, 127), P(loop, 0, 1),
};
#undef P

float *sb_instr_param(sb_instr *in, const char *name, float *min, float *max) {
    for (size_t i = 0; i < sizeof PARAMS / sizeof PARAMS[0]; i++) {
        if (SDL_strcmp(PARAMS[i].name, name) == 0) {
            *min = PARAMS[i].min;
            *max = PARAMS[i].max;
            return (float *)((char *)in + PARAMS[i].off);
        }
    }
    return NULL;
}

/* --- Voices ------------------------------------------------------------- */

static double beats_to_samples(double beats) { return beats * 60.0 / A.bpm * SB_RATE; }

static void log_note(int track, float note, float vel) {
    A.log[A.log_head % SB_EVENT_LOG] = (sb_note_log){ track, note, vel, A.beat };
    A.log_head++;
}

static void note_on(sb_track *t, int ti, float note, float vel, float dur_beats) {
    const sb_instr *in = &t->in;
    int poly = (int)in->poly;
    poly = poly < 1 ? 1 : poly > SB_MAX_VOICES ? SB_MAX_VOICES : poly;
    sb_voice *v = &t->v[0];
    if (poly > 1) {
        for (int i = 0; i < poly; i++) {
            if (!t->v[i].active) { v = &t->v[i]; break; }
            if (t->v[i].age < v->age) v = &t->v[i]; /* steal the oldest */
        }
    }
    bool legato = poly == 1 && v->active && in->glide > 0;
    if (!legato) {
        v->note = note;
        v->phase[0] = v->phase[1] = v->phase[2] = 0;
        v->lfo_phase = 0;
        v->svf = (sb_svf){ 0 };
        v->t = 0;
        v->spos = 0;
    }
    v->active = true;
    v->target = note;
    v->vel = vel;
    v->gate = (int)beats_to_samples(dur_beats > 0 ? dur_beats : 0.25);
    if (v->gate < 1) v->gate = 1;
    v->ctrl = 0;
    v->age = ++t->ages;
    sb_env_gate(&v->amp, true, in->r);
    sb_env_gate(&v->fenv, true, in->fr);
    log_note(ti + 1, note, vel);
}

static void voice_control(const sb_instr *in, sb_voice *v, float lfo) {
    float pitch = v->note + in->octave * 12.0f + in->pitch_env * expf(-v->t / in->pitch_decay);
    if (in->lfo_target == 1) pitch += lfo * in->lfo_depth;
    for (int i = 0; i < 3; i++) v->hz[i] = sb_note_hz(pitch + in->detune[i]);
    if (in->sample >= 0 && (int)in->sample < A.sample_count) {
        int s = (int)in->sample;
        v->sstep = powf(2.0f, (pitch - in->root) / 12.0f) * A.samples[s].rate / SB_RATE;
    }
    if (in->filter != SB_FILTER_OFF) {
        float oct = in->fenv * v->fenv.level + in->keytrack * (v->note - 60.0f) / 12.0f;
        if (in->lfo_target == 2) oct += lfo * in->lfo_depth / 12.0f;
        sb_svf_set(&v->svf, in->cutoff * powf(2.0f, oct), in->res);
    }
}

static float voice_tick(sb_track *t, sb_voice *v) {
    const sb_instr *in = &t->in;
    if (in->glide > 0 && v->note != v->target) {
        v->note += (v->target - v->note) * (1.0f - expf(-1.0f / (in->glide * SB_RATE)));
        if (fabsf(v->target - v->note) < 0.001f) v->note = v->target;
    } else {
        v->note = v->target;
    }
    float lfo = sinf(2.0f * SB_PI * v->lfo_phase);
    v->lfo_phase += in->lfo_rate / SB_RATE;
    v->lfo_phase -= floorf(v->lfo_phase);
    if (v->ctrl-- <= 0) {
        voice_control(in, v, lfo);
        v->ctrl = CONTROL - 1;
    }
    float s = 0;
    for (int i = 0; i < 3; i++)
        if (in->wave[i] != SB_WAVE_OFF) s += in->level[i] * sb_osc_tick(&v->phase[i], in->wave[i], v->hz[i], in->pw, &t->rng);
    if (in->noise > 0) s += in->noise * sb_noise(&t->rng);
    if (in->sample >= 0 && (int)in->sample < A.sample_count) {
        int si = (int)in->sample, len = A.samples[si].len;
        if (in->loop > 0.5f && v->spos >= len) v->spos = fmod(v->spos, len);
        if (v->spos < len - 1) {
            int i0 = (int)v->spos;
            float f = (float)(v->spos - i0);
            const float *d = A.samples[si].data;
            s += d[i0] + (d[i0 + 1] - d[i0]) * f;
        }
        v->spos += v->sstep;
    }
    sb_env_tick(&v->fenv, in->fa, in->fd, in->fs);
    if (in->filter != SB_FILTER_OFF) s = sb_svf_tick(&v->svf, in->filter, s);
    float amp = sb_env_tick(&v->amp, in->a, in->d, in->s) * v->vel;
    if (in->lfo_target == 3) amp *= 1.0f - in->lfo_depth / 24.0f * (0.5f + 0.5f * lfo);
    if (v->gate > 0 && --v->gate == 0) {
        sb_env_gate(&v->amp, false, in->r);
        sb_env_gate(&v->fenv, false, in->fr);
    }
    if (v->amp.stage == SB_ENV_IDLE) v->active = false;
    v->t += 1.0f / SB_RATE;
    return s * amp;
}

/* --- Sequencer ---------------------------------------------------------- */

static int section_at(double beat) {
    if (A.sections == 0) return -1;
    double total = A.sec_start[A.sections], pos = fmod(beat, total);
    if (pos < 0) pos += total;
    int i = 0;
    while (i < A.sections - 1 && pos >= A.sec_start[i + 1]) i++;
    return i;
}

static bool track_plays(int ti, double beat) {
    int s = section_at(beat);
    return s < 0 || (A.sec_mask[s] >> ti) & 1u;
}

static void collect(const sb_track *t, int ti, int buf, double b0, double from, double to, double bps,
                    int n, sb_trig *trig, int *nt) {
    double len = t->length[buf];
    if (len <= 0 || bps <= 0) return;
    for (int i = 0; i < t->count[buf]; i++) {
        const sb_event *e = &t->ev[buf][i];
        double at = e->beat + ceil((from - e->beat) / len) * len;
        for (; at < to && *nt < MAX_TRIG; at += len) {
            if (!track_plays(ti, at)) continue;
            int off = (int)((at - b0) / bps);
            trig[(*nt)++] = (sb_trig){ off < 0 ? 0 : off >= n ? n - 1 : off, e->note, e->vel, e->dur };
        }
    }
}

static void render_track(sb_track *t, int ti, int n, double b0, double bps, float *ml, float *mr, float *sl, float *sr) {
    sb_trig trig[MAX_TRIG];
    int nt = 0;
    double b1 = b0 + bps * n;
    /* half-open [b0, b1); when stopped (b0 == b1) changes due now still apply */
    bool swap_now = t->pending && (t->pending_at < b1 || (bps <= 0 && t->pending_at <= b1));
    double swap = swap_now ? (t->pending_at > b0 ? t->pending_at : b0) : b1;
    if (t->mute_pending && (t->mute_at < b1 || (bps <= 0 && t->mute_at <= b1))) {
        t->muted = t->mute_next;
        t->mute_pending = false;
    }
    if (!t->muted) collect(t, ti, t->cur, b0, b0, swap, bps, n, trig, &nt);
    if (swap_now) {
        t->cur ^= 1;
        t->pending = false;
        if (!t->muted) collect(t, ti, t->cur, b0, swap, b1, bps, n, trig, &nt);
    }
    for (int i = 1; i < nt; i++) /* insertion sort by offset; nt is small */
        for (int j = i; j > 0 && trig[j].off < trig[j - 1].off; j--) {
            sb_trig tmp = trig[j]; trig[j] = trig[j - 1]; trig[j - 1] = tmp;
        }
    const sb_instr *in = &t->in;
    float pan = in->pan, gl = cosf((pan + 1) * SB_PI / 4), gr = sinf((pan + 1) * SB_PI / 4);
    float delay_s = (float)(in->delay_time * 60.0 / A.bpm), acc = 0;
    for (int i = 0, k = 0; i < n; i++) {
        for (; k < nt && trig[k].off == i; k++) note_on(t, ti, trig[k].note, trig[k].vel, trig[k].dur);
        float s = 0;
        for (int v = 0; v < SB_MAX_VOICES; v++)
            if (t->v[v].active) s += voice_tick(t, &t->v[v]);
        s = sb_crush(sb_drive(s, in->drive), in->crush) * in->gain;
        float l = s * gl, r = s * gr;
        if (t->delay && in->delay_mix > 0) sb_delay_tick(t->delay, &l, &r, delay_s, in->delay_fb, in->delay_mix);
        ml[i] += l; mr[i] += r;
        sl[i] += l * in->reverb; sr[i] += r * in->reverb;
        acc += l * l + r * r;
    }
    float rms = sqrtf(acc / (2.0f * n));
    t->rms = rms > t->rms ? rms : t->rms * 0.9f + rms * 0.1f;
}

static void render_locked(float *out, int frames) {
    float ml[CHUNK], mr[CHUNK], sl[CHUNK], sr[CHUNK];
    double bps = A.playing ? A.bpm / 60.0 / SB_RATE : 0.0;
    float acc = 0;
    for (int done = 0; done < frames; done += CHUNK) {
        int n = frames - done < CHUNK ? frames - done : CHUNK;
        SDL_memset(ml, 0, sizeof ml); SDL_memset(mr, 0, sizeof mr);
        SDL_memset(sl, 0, sizeof sl); SDL_memset(sr, 0, sizeof sr);
        for (int i = 0; i < A.now_count; i++) {
            sb_track *t = &A.tracks[A.now[i].track];
            note_on(t, A.now[i].track, A.now[i].note, A.now[i].vel, A.now[i].dur);
        }
        A.now_count = 0;
        for (int ti = 0; ti < SB_MAX_TRACKS; ti++)
            if (A.tracks[ti].used) render_track(&A.tracks[ti], ti, n, A.beat, bps, ml, mr, sl, sr);
        for (int i = 0; i < n; i++) {
            float rl, rr;
            sb_reverb_tick(&A.reverb, sl[i], sr[i], &rl, &rr, A.rev_decay, A.rev_damp);
            float l = sb_limiter_tick(&A.lim[0], (ml[i] + rl) * A.gain);
            float r = sb_limiter_tick(&A.lim[1], (mr[i] + rr) * A.gain);
            out[(done + i) * 2] = l;
            out[(done + i) * 2 + 1] = r;
            A.scope[A.scope_pos] = 0.5f * (l + r);
            A.scope_pos = (A.scope_pos + 1) % SCOPE;
            acc += l * l + r * r;
            float p = fabsf(l) > fabsf(r) ? fabsf(l) : fabsf(r);
            A.master_peak = p > A.master_peak ? p : A.master_peak * 0.9999f;
        }
        A.beat += bps * n;
    }
    float rms = frames > 0 ? sqrtf(acc / (2.0f * frames)) : 0.0f;
    A.master_rms = rms > A.master_rms ? rms : A.master_rms * 0.8f + rms * 0.2f;
}

/* --- Device and public API ---------------------------------------------- */

static void SDLCALL device_cb(void *ud, SDL_AudioStream *stream, int additional, int total) {
    float buf[CHUNK * 2];
    for (int frames = additional / (int)(2 * sizeof(float)); frames > 0; frames -= CHUNK) {
        int n = frames < CHUNK ? frames : CHUNK;
        render_locked(buf, n); /* SDL holds the stream lock during this callback */
        SDL_PutAudioStreamData(stream, buf, n * (int)(2 * sizeof(float)));
    }
}

bool sb_audio_init(bool open_device) {
    sb_audio_shutdown();
    A.bpm = 120.0f;
    A.gain = 0.8f;
    A.rev_decay = 0.8f;
    A.rev_damp = 0.4f;
    A.playing = true;
    sb_reverb_init(&A.reverb, 1.0f);
    for (int i = 0; i < SB_MAX_TRACKS; i++) A.tracks[i].rng = 0x1234567u + (uint32_t)i * 7919u;
    if (!open_device) return true;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "no audio: %s", SDL_GetError());
        return false;
    }
    SDL_AudioSpec spec = { SDL_AUDIO_F32, 2, SB_RATE };
    A.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, device_cb, NULL);
    if (!A.stream) {
        SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "no audio device: %s", SDL_GetError());
        return false;
    }
    SDL_ResumeAudioStreamDevice(A.stream);
    return true;
}

bool sb_audio_has_device(void) { return A.stream != NULL; }

void sb_audio_shutdown(void) {
    if (A.stream) SDL_DestroyAudioStream(A.stream);
    for (int i = 0; i < SB_MAX_TRACKS; i++) SDL_free(A.tracks[i].delay);
    for (int i = 0; i < A.sample_count; i++) SDL_free(A.samples[i].data);
    SDL_zero(A);
}

void sb_audio_render(float *out, int frames) {
    lock();
    render_locked(out, frames);
    unlock();
}

void sb_audio_set_tempo(float bpm) {
    lock();
    A.bpm = bpm < 20.0f ? 20.0f : bpm > 400.0f ? 400.0f : bpm;
    unlock();
}

void sb_audio_seek(double beat) { lock(); A.beat = beat; unlock(); }
void sb_audio_set_playing(bool playing) { lock(); A.playing = playing; unlock(); }

void sb_audio_set_master(float gain, float size, float decay, float damp) {
    lock();
    A.gain = gain;
    sb_reverb_init(&A.reverb, size);
    A.rev_decay = decay < 0 ? 0 : decay > 0.98f ? 0.98f : decay;
    A.rev_damp = damp < 0 ? 0 : damp > 0.99f ? 0.99f : damp;
    unlock();
}

static sb_track *track_at(int track) {
    return track >= 0 && track < SB_MAX_TRACKS ? &A.tracks[track] : NULL;
}

bool sb_audio_set_instr(int track, const sb_instr *in) {
    sb_track *t = track_at(track);
    if (!t) return false;
    sb_delay *fresh = in->delay_mix > 0 && !t->delay ? SDL_calloc(1, sizeof(sb_delay)) : NULL;
    lock();
    t->in = *in;
    t->used = true;
    if (fresh) t->delay = fresh;
    unlock();
    return true;
}

bool sb_audio_set_param(int track, const char *name, float value) {
    sb_track *t = track_at(track);
    float lo, hi;
    if (!t || !t->used) return false;
    sb_instr in = t->in;
    float *p = sb_instr_param(&in, name, &lo, &hi);
    if (!p) return false;
    *p = value < lo ? lo : value > hi ? hi : value;
    return sb_audio_set_instr(track, &in);
}

bool sb_audio_set_pattern(int track, const sb_event *events, int count, double length, double quantum) {
    sb_track *t = track_at(track);
    if (!t || count < 0 || count > SB_MAX_EVENTS || length < 0) return false;
    lock();
    int next = t->cur ^ 1;
    SDL_memcpy(t->ev[next], events, sizeof(sb_event) * (size_t)count);
    t->count[next] = count;
    t->length[next] = length;
    t->pending = true;
    t->pending_at = quantum > 0 ? ceil(A.beat / quantum - 1e-9) * quantum : A.beat;
    unlock();
    return true;
}

bool sb_audio_set_mute(int track, bool muted, double quantum) {
    sb_track *t = track_at(track);
    if (!t) return false;
    lock();
    t->mute_pending = true;
    t->mute_next = muted;
    t->mute_at = quantum > 0 ? ceil(A.beat / quantum - 1e-9) * quantum : A.beat;
    unlock();
    return true;
}

bool sb_audio_set_arrangement(double bpb, const int *bars, const uint32_t *masks, int count) {
    if (count < 0 || count > SB_MAX_SECTIONS || bpb <= 0) return false;
    for (int i = 0; i < count; i++)
        if (bars[i] <= 0) return false;
    lock();
    A.sections = count;
    A.sec_start[0] = 0;
    for (int i = 0; i < count; i++) {
        A.sec_start[i + 1] = A.sec_start[i] + bars[i] * bpb;
        A.sec_mask[i] = masks[i];
    }
    unlock();
    return true;
}

bool sb_audio_clear_track(int track) {
    sb_track *t = track_at(track);
    if (!t) return false;
    lock();
    sb_delay *d = t->delay;
    uint32_t rng = t->rng;
    SDL_zerop(t);
    t->rng = rng;
    unlock();
    SDL_free(d);
    return true;
}

bool sb_audio_note(int track, float note, float vel, float dur) {
    sb_track *t = track_at(track);
    if (!t || !t->used) return false;
    lock();
    bool ok = A.now_count < (int)SDL_arraysize(A.now);
    if (ok) A.now[A.now_count++] = (sb_now){ track, note, vel, dur };
    unlock();
    return ok;
}

int sb_audio_load_sample(const char *path) {
    SDL_AudioSpec spec, mono;
    Uint8 *buf = NULL, *conv = NULL;
    Uint32 len = 0;
    int conv_len = 0;
    if (A.sample_count >= SB_MAX_SAMPLES || !SDL_LoadWAV(path, &spec, &buf, &len)) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "cannot load sample %s: %s", path, SDL_GetError());
        return -1;
    }
    mono = (SDL_AudioSpec){ SDL_AUDIO_F32, 1, spec.freq };
    bool ok = SDL_ConvertAudioSamples(&spec, buf, (int)len, &mono, &conv, &conv_len);
    SDL_free(buf);
    if (!ok) return -1;
    lock();
    int id = A.sample_count++;
    A.samples[id].data = (float *)conv;
    A.samples[id].len = conv_len / (int)sizeof(float);
    A.samples[id].rate = (float)spec.freq;
    unlock();
    return id;
}

void sb_audio_analyze(sb_audio_analysis *out) {
    float re[1024], im[1024];
    lock();
    for (int i = 0; i < 1024; i++) {
        float w = 0.5f - 0.5f * cosf(2.0f * SB_PI * i / 1023.0f); /* Hann window */
        re[i] = A.scope[(A.scope_pos - 1024 + i + SCOPE) % SCOPE] * w;
        im[i] = 0;
    }
    out->master_rms = A.master_rms;
    out->master_peak = A.master_peak;
    for (int i = 0; i < SB_MAX_TRACKS; i++) out->track_rms[i] = A.tracks[i].rms;
    out->beat = A.beat;
    out->bpm = A.bpm;
    out->section = section_at(A.beat);
    unlock();
    sb_fft(re, im, 1024);
    static const float edges[SB_SPECTRUM_BANDS + 1] = { 20, 60, 150, 400, 1000, 2500, 6000, 12000, 24000 };
    for (int b = 0; b < SB_SPECTRUM_BANDS; b++) {
        int lo = (int)(edges[b] * 1024 / SB_RATE), hi = (int)(edges[b + 1] * 1024 / SB_RATE);
        if (hi > 512) hi = 512;
        if (hi <= lo) hi = lo + 1;
        float sum = 0;
        for (int k = lo; k < hi; k++) sum += re[k] * re[k] + im[k] * im[k];
        out->bands[b] = sqrtf(sum / (float)(hi - lo)) / 256.0f;
    }
}

int sb_audio_events(unsigned *cursor, sb_note_log *out, int max) {
    lock();
    if (A.log_head - *cursor > SB_EVENT_LOG) *cursor = A.log_head - SB_EVENT_LOG;
    int n = 0;
    for (; *cursor != A.log_head && n < max; (*cursor)++) out[n++] = A.log[*cursor % SB_EVENT_LOG];
    unlock();
    return n;
}

bool sb_wav_write(const char *path, const float *frames, int count) {
    SDL_IOStream *io = SDL_IOFromFile(path, "wb");
    if (!io) return false;
    Uint32 data = (Uint32)count * 4;
    bool ok = SDL_WriteIO(io, "RIFF", 4) && SDL_WriteU32LE(io, 36 + data) && SDL_WriteIO(io, "WAVEfmt ", 8) &&
              SDL_WriteU32LE(io, 16) && SDL_WriteU16LE(io, 1) && SDL_WriteU16LE(io, 2) &&
              SDL_WriteU32LE(io, SB_RATE) && SDL_WriteU32LE(io, SB_RATE * 4) && SDL_WriteU16LE(io, 4) &&
              SDL_WriteU16LE(io, 16) && SDL_WriteIO(io, "data", 4) && SDL_WriteU32LE(io, data);
    for (int i = 0; ok && i < count * 2; i++) {
        float v = frames[i] < -1.0f ? -1.0f : frames[i] > 1.0f ? 1.0f : frames[i];
        ok = SDL_WriteS16LE(io, (Sint16)(v * 32767.0f));
    }
    return SDL_CloseIO(io) && ok;
}
