#include "utest.h"
#include "audio/audio.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>

#define BEAT_FRAMES 24000 /* one beat at 120 bpm */

static float *render_beats(double beats) {
    int n = (int)(beats * BEAT_FRAMES);
    float *buf = malloc(sizeof(float) * 2 * (size_t)n);
    sb_audio_render(buf, n);
    return buf;
}

static float peak(const float *buf, int frames) {
    float p = 0;
    for (int i = 0; i < frames * 2; i++) p = fmaxf(p, fabsf(buf[i]));
    return p;
}

static int drain(unsigned *cur, sb_note_log *log) { return sb_audio_events(cur, log, SB_EVENT_LOG); }

UTEST(audio, instrument_params) {
    sb_instr in = sb_instr_default();
    float lo, hi;
    float *p = sb_instr_param(&in, "cutoff", &lo, &hi);
    ASSERT_TRUE(p == &in.cutoff);
    ASSERT_EQ(20.0f, lo);
    ASSERT_TRUE(sb_instr_param(&in, "detune2", &lo, &hi) == &in.detune[1]);
    ASSERT_TRUE(sb_instr_param(&in, "nope", &lo, &hi) == NULL);
}

UTEST(audio, pattern_plays_and_logs) {
    ASSERT_TRUE(sb_audio_init(false));
    ASSERT_FALSE(sb_audio_has_device());
    sb_instr in = sb_instr_default();
    ASSERT_TRUE(sb_audio_set_instr(0, &in));
    ASSERT_FALSE(sb_audio_set_instr(SB_MAX_TRACKS, &in));
    sb_event ev[] = { { 0, 0.5f, 60, 1 }, { 1, 0.5f, 64, 0.5f } };
    ASSERT_TRUE(sb_audio_set_pattern(0, ev, 2, 2, 0));
    ASSERT_FALSE(sb_audio_set_pattern(-1, ev, 2, 2, 0));
    ASSERT_FALSE(sb_audio_set_pattern(0, ev, SB_MAX_EVENTS + 1, 2, 0));
    float *buf = render_beats(3.95); /* stop short of beat 4 so float drift cannot add its note */
    ASSERT_GT(peak(buf, 3 * BEAT_FRAMES), 0.05f);
    free(buf);
    sb_note_log log[SB_EVENT_LOG];
    unsigned cur = 0;
    ASSERT_EQ(4, drain(&cur, log));
    ASSERT_EQ(1, log[0].track);
    ASSERT_EQ(60.0f, log[0].note);
    ASSERT_NEAR(1.0, log[1].beat, 0.02);
    ASSERT_NEAR(3.0, log[3].beat, 0.02);
    sb_audio_analysis a;
    sb_audio_analyze(&a);
    ASSERT_NEAR(3.95, a.beat, 1e-6);
    ASSERT_GT(a.track_rms[0], 0.0f);
    ASSERT_EQ(-1, a.section);
    sb_audio_shutdown();
}

UTEST(audio, quantized_pattern_and_mute) {
    sb_audio_init(false);
    sb_instr in = sb_instr_default();
    sb_audio_set_instr(0, &in);
    sb_event a[] = { { 0, 0.1f, 50, 1 } }, b[] = { { 0, 0.1f, 70, 1 } };
    sb_audio_set_pattern(0, a, 1, 1, 0);
    free(render_beats(1.5));
    sb_audio_set_pattern(0, b, 1, 1, 4); /* switches at beat 4 */
    free(render_beats(4));
    sb_note_log log[SB_EVENT_LOG];
    unsigned cur = 0;
    int n = drain(&cur, log);
    ASSERT_EQ(6, n);
    for (int i = 0; i < n; i++) ASSERT_EQ(log[i].beat < 3.9 ? 50.0f : 70.0f, log[i].note);
    ASSERT_TRUE(sb_audio_set_mute(0, true, 8)); /* now at 5.5: mutes from beat 8 */
    ASSERT_FALSE(sb_audio_set_mute(99, true, 0));
    free(render_beats(4.5));
    n = drain(&cur, log);
    ASSERT_EQ(2, n); /* 5.5 .. 10: notes at 6 and 7; 8 and 9 are muted */
    sb_audio_set_mute(0, false, 0);
    free(render_beats(1));
    ASSERT_EQ(1, drain(&cur, log));
    sb_audio_shutdown();
}

UTEST(audio, arrangement) {
    sb_audio_init(false);
    sb_instr in = sb_instr_default();
    sb_audio_set_instr(0, &in);
    sb_audio_set_instr(1, &in);
    sb_event e[] = { { 0, 0.1f, 60, 1 } };
    sb_audio_set_pattern(0, e, 1, 1, 0);
    sb_audio_set_pattern(1, e, 1, 1, 0);
    int bars[] = { 1, 1 };
    uint32_t masks[] = { 1u, 3u }; /* track 0 always, track 1 only in section 2 */
    ASSERT_TRUE(sb_audio_set_arrangement(2, bars, masks, 2));
    int bad_bars[] = { 0 };
    ASSERT_FALSE(sb_audio_set_arrangement(2, bad_bars, masks, 1));
    ASSERT_FALSE(sb_audio_set_arrangement(0, bars, masks, 2));
    ASSERT_FALSE(sb_audio_set_arrangement(2, bars, masks, SB_MAX_SECTIONS + 1));
    free(render_beats(6)); /* sections: [0,2) [2,4) [4,6)=first again */
    sb_note_log log[SB_EVENT_LOG];
    unsigned cur = 0;
    int n = drain(&cur, log), t1 = 0;
    for (int i = 0; i < n; i++)
        if (log[i].track == 2) { t1++; ASSERT_TRUE(log[i].beat >= 1.99 && log[i].beat < 4); }
    ASSERT_EQ(2, t1);
    ASSERT_EQ(8, n);
    sb_audio_analysis a;
    sb_audio_seek(2.5);
    sb_audio_analyze(&a);
    ASSERT_EQ(1, a.section);
    sb_audio_seek(-0.5); /* negative positions wrap */
    sb_audio_analyze(&a);
    ASSERT_EQ(1, a.section);
    ASSERT_TRUE(sb_audio_set_arrangement(2, NULL, NULL, 0));
    sb_audio_shutdown();
}

UTEST(audio, voices_and_modulation) {
    sb_audio_init(false);
    sb_instr in = sb_instr_default();
    in.wave[1] = SB_WAVE_SQUARE;
    in.wave[2] = SB_WAVE_TRI;
    in.noise = 0.2f;
    in.poly = 2;
    in.pitch_env = 12;
    in.lfo_target = 1;
    in.lfo_depth = 1;
    in.drive = 0.5f;
    in.crush = 8;
    in.delay_mix = 0.5f;
    in.reverb = 0.5f;
    sb_audio_set_instr(0, &in);
    ASSERT_TRUE(sb_audio_note(0, 60, 1, 1));
    ASSERT_TRUE(sb_audio_note(0, 64, 1, 1));
    ASSERT_TRUE(sb_audio_note(0, 67, 1, 1)); /* steals the oldest voice */
    ASSERT_FALSE(sb_audio_note(5, 60, 1, 1)); /* unused track */
    ASSERT_FALSE(sb_audio_note(-1, 60, 1, 1));
    float *buf = render_beats(1);
    ASSERT_GT(peak(buf, BEAT_FRAMES), 0.01f);
    free(buf);
    for (int target = 2; target <= 3; target++) {
        ASSERT_TRUE(sb_audio_set_param(0, "lfo_target", 0) == false); /* not a float parameter */
        in.lfo_target = target;
        in.filter = target == 2 ? SB_FILTER_HP : SB_FILTER_OFF;
        sb_audio_set_instr(0, &in);
        sb_audio_note(0, 60, 1, 0); /* zero duration: default length */
        free(render_beats(0.5));
    }
    /* mono glide: second note slides from the first */
    in.poly = 1;
    in.glide = 0.05f;
    sb_audio_set_instr(0, &in);
    sb_audio_note(0, 48, 1, 2);
    free(render_beats(0.25));
    sb_audio_note(0, 60, 1, 2);
    free(render_beats(1));
    ASSERT_TRUE(sb_audio_set_param(0, "cutoff", 1e9f)); /* clamped */
    ASSERT_FALSE(sb_audio_set_param(0, "bogus", 1));
    ASSERT_FALSE(sb_audio_set_param(7, "cutoff", 1));
    ASSERT_FALSE(sb_audio_set_param(99, "cutoff", 1));
    for (int i = 0; i < 40; i++) sb_audio_note(0, 60, 1, 1); /* queue overflow is refused, not fatal */
    free(render_beats(0.1));
    ASSERT_TRUE(sb_audio_clear_track(0));
    ASSERT_FALSE(sb_audio_clear_track(SB_MAX_TRACKS));
    sb_audio_shutdown();
}

UTEST(audio, transport_and_master) {
    sb_audio_init(false);
    sb_audio_set_tempo(5);
    sb_audio_analysis a;
    sb_audio_analyze(&a);
    ASSERT_EQ(20.0f, a.bpm);
    sb_audio_set_tempo(1000);
    sb_audio_analyze(&a);
    ASSERT_EQ(400.0f, a.bpm);
    sb_audio_set_tempo(120);
    sb_audio_set_master(0.5f, 1.0f, -1, -1);
    sb_audio_set_master(0.5f, 1.0f, 2, 2);
    sb_audio_set_playing(false);
    sb_instr in = sb_instr_default();
    sb_audio_set_instr(0, &in);
    sb_event e[] = { { 0, 0.1f, 60, 1 } };
    sb_audio_set_pattern(0, e, 1, 1, 4);
    sb_audio_set_mute(0, true, 0);
    free(render_beats(1));
    sb_audio_analyze(&a);
    ASSERT_EQ(0.0, a.beat); /* stopped: time does not move */
    sb_audio_set_playing(true);
    free(render_beats(1));
    sb_audio_analyze(&a);
    ASSERT_NEAR(1.0, a.beat, 1e-6);
    /* spectrum: a held low sine shows up in the low bands */
    sb_audio_set_mute(0, false, 0);
    in.wave[0] = SB_WAVE_SINE;
    in.filter = SB_FILTER_OFF;
    in.s = 1;
    sb_audio_set_instr(0, &in);
    sb_audio_note(0, 33, 1, 8); /* 55 Hz */
    free(render_beats(1));
    sb_audio_analyze(&a);
    ASSERT_GT(a.bands[0], a.bands[6]);
    sb_audio_shutdown();
}

UTEST(audio, event_log_overflow) {
    sb_audio_init(false);
    sb_instr in = sb_instr_default();
    sb_audio_set_instr(0, &in);
    sb_event e[] = { { 0, 0.01f, 60, 1 } };
    sb_audio_set_pattern(0, e, 1, 0.0625, 0);
    free(render_beats(20)); /* 320 notes */
    sb_note_log log[8];
    unsigned cur = 0;
    ASSERT_EQ(8, sb_audio_events(&cur, log, 8));
    ASSERT_GT(cur, 64u); /* skipped what fell out of the ring */
    ASSERT_TRUE(sb_audio_set_pattern(0, e, 1, 0, 0)); /* length 0: silent */
    free(render_beats(1));
    sb_audio_shutdown();
}

UTEST(audio, samples_and_wav) {
    sb_audio_init(false);
    const char *path = SB_BINARY_DIR "/unit_sample.wav";
    static float frames[2 * 4800];
    for (int i = 0; i < 4800; i++) frames[2 * i] = frames[2 * i + 1] = sinf(2 * SB_PI * 440 * i / SB_RATE) * 1.5f;
    ASSERT_TRUE(sb_wav_write(path, frames, 4800));
    ASSERT_FALSE(sb_wav_write(SB_BINARY_DIR "/no/such/dir/x.wav", frames, 10));
    int id = sb_audio_load_sample(path);
    ASSERT_EQ(0, id);
    ASSERT_EQ(-1, sb_audio_load_sample(SB_BINARY_DIR "/missing.wav"));
    sb_instr in = sb_instr_default();
    in.wave[0] = SB_WAVE_OFF;
    in.sample = 0;
    in.root = 60;
    in.loop = 1;
    in.s = 1;
    sb_audio_set_instr(0, &in);
    sb_audio_note(0, 72, 1, 4);
    float *buf = render_beats(1);
    ASSERT_GT(peak(buf, BEAT_FRAMES), 0.1f);
    free(buf);
    in.loop = 0;
    sb_audio_set_instr(0, &in);
    sb_audio_note(0, 60, 1, 4);
    free(render_beats(1));
    for (int i = 1; i < SB_MAX_SAMPLES; i++) sb_audio_load_sample(path);
    ASSERT_EQ(-1, sb_audio_load_sample(path)); /* table full */
    sb_audio_shutdown();
}

UTEST(audio, device) {
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    ASSERT_TRUE(sb_audio_init(true));
    ASSERT_TRUE(sb_audio_has_device());
    sb_instr in = sb_instr_default();
    sb_audio_set_instr(0, &in);
    sb_audio_note(0, 60, 1, 1);
    SDL_Delay(100); /* let the device thread pull a few buffers */
    sb_audio_analysis a;
    sb_audio_analyze(&a);
    ASSERT_GT(a.beat, 0.0);
    sb_audio_shutdown();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
