#ifndef SB_AUDIO_H
#define SB_AUDIO_H
/* Synth + sequencer engine. Main-thread calls lock the device stream; the device callback renders. */
#include <stdbool.h>
#include "audio/dsp.h"

#define SB_MAX_TRACKS 32
#define SB_MAX_VOICES 8
#define SB_MAX_EVENTS 512
#define SB_MAX_SAMPLES 64
#define SB_EVENT_LOG 256
#define SB_SPECTRUM_BANDS 8
#define SB_MAX_SECTIONS 64

/* Instrument parameters. Float fields are set by name from Lua (see sb_instr_param). */
typedef struct sb_instr {
    int wave[3];              /* SB_WAVE_* per oscillator */
    int filter;               /* SB_FILTER_* */
    int lfo_target;           /* 0 none, 1 pitch, 2 cutoff, 3 amp */
    float detune[3];          /* semitones */
    float level[3];
    float pw, noise, octave;
    float cutoff, res, fenv, keytrack;
    float a, d, s, r;         /* amp envelope */
    float fa, fd, fs, fr;     /* filter envelope */
    float pitch_env, pitch_decay;
    float lfo_rate, lfo_depth;
    float glide, gain, pan, poly;
    float drive, crush, delay_time, delay_fb, delay_mix, reverb;
    float sample, root, loop;
} sb_instr;

typedef struct { double beat; float dur, note, vel; } sb_event;

typedef struct { int track; float note, vel; double beat; } sb_note_log;

typedef struct {
    float master_rms, master_peak;
    float bands[SB_SPECTRUM_BANDS];
    float track_rms[SB_MAX_TRACKS];
    double beat;
    float bpm;
    int section;              /* index into the arrangement, -1 if none */
} sb_audio_analysis;

sb_instr sb_instr_default(void);
/* Pointer to the named float parameter inside instr, with its allowed range; NULL if unknown. */
float *sb_instr_param(sb_instr *instr, const char *name, float *min, float *max);

bool sb_audio_init(bool open_device);
void sb_audio_shutdown(void);
bool sb_audio_has_device(void);

/* Renders frames of interleaved stereo into out (also used by the device callback). */
void sb_audio_render(float *out, int frames);

void sb_audio_set_tempo(float bpm);
void sb_audio_seek(double beat);
void sb_audio_set_playing(bool playing);
void sb_audio_set_master(float gain, float reverb_size, float reverb_decay, float reverb_damp);

bool sb_audio_set_instr(int track, const sb_instr *instr);
bool sb_audio_set_param(int track, const char *name, float value);
/* Replaces the track's loop; takes effect at the next multiple of quantum beats (0 = now). */
bool sb_audio_set_pattern(int track, const sb_event *events, int count, double length, double quantum);
bool sb_audio_set_mute(int track, bool muted, double quantum);
/* Song arrangement: sections of bars[i] bars in which only tracks in masks[i] (bit = track) play.
   The arrangement loops. count 0 removes it (every track plays). */
bool sb_audio_set_arrangement(double beats_per_bar, const int *bars, const uint32_t *masks, int count);
bool sb_audio_clear_track(int track);
bool sb_audio_note(int track, float note, float vel, float dur_beats);

/* Loads a WAV (any format SDL reads) as a mono sample; returns its id or -1. */
int sb_audio_load_sample(const char *path);

void sb_audio_analyze(sb_audio_analysis *out);
/* Copies note-on events logged since *cursor; returns count and advances the cursor. */
int sb_audio_events(unsigned *cursor, sb_note_log *out, int max);

/* Writes interleaved stereo float frames as a 16-bit PCM WAV file. */
bool sb_wav_write(const char *path, const float *frames, int count);

void sb_audio_register_api(void);

#endif
