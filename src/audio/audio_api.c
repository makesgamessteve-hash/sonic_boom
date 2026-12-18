/* sb.audio.*: Lua bindings for the synth and sequencer. Track ids are 1-based in Lua. */
#include "audio/audio.h"
#include "core/vfs.h"
#include "core/web.h"
#include "script/script.h"
#include <SDL3/SDL.h>

static unsigned g_event_cursor;

static int track_arg(lua_State *L, int idx) {
    lua_Integer t = luaL_checkinteger(L, idx);
    luaL_argcheck(L, t >= 1 && t <= SB_MAX_TRACKS, idx, "track id out of range");
    return (int)t - 1;
}

/* Numbers may be given directly or as knob tables { value = n, ... }. */
static int value_of(lua_State *L, int idx, float *out) {
    if (lua_istable(L, idx)) {
        lua_getfield(L, idx, "value");
        int ok = lua_isnumber(L, -1);
        *out = (float)lua_tonumber(L, -1);
        lua_pop(L, 1);
        return ok;
    }
    *out = (float)lua_tonumber(L, idx);
    return lua_isnumber(L, idx);
}

static int lookup(const char *s, const char *const *names) {
    for (int i = 0; names[i]; i++)
        if (SDL_strcmp(s, names[i]) == 0) return i;
    return -1;
}

static const char *const WAVES[] = { "off", "sine", "saw", "square", "tri", "noise", NULL };
static const char *const FILTERS[] = { "off", "lp", "hp", "bp", "notch", NULL };
static const char *const LFO_TARGETS[] = { "none", "pitch", "cutoff", "amp", NULL };

static int l_instrument(lua_State *L) {
    int track = track_arg(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    sb_instr in = sb_instr_default();
    lua_pushnil(L);
    while (lua_next(L, 2)) {
        const char *key = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : "?";
        int *choice = NULL;
        const char *const *names = NULL;
        if (SDL_strcmp(key, "wave") == 0 || SDL_strcmp(key, "wave1") == 0) { choice = &in.wave[0]; names = WAVES; }
        else if (SDL_strcmp(key, "wave2") == 0) { choice = &in.wave[1]; names = WAVES; }
        else if (SDL_strcmp(key, "wave3") == 0) { choice = &in.wave[2]; names = WAVES; }
        else if (SDL_strcmp(key, "filter") == 0) { choice = &in.filter; names = FILTERS; }
        else if (SDL_strcmp(key, "lfo_target") == 0) { choice = &in.lfo_target; names = LFO_TARGETS; }
        if (choice) {
            int v = lua_type(L, -1) == LUA_TSTRING ? lookup(lua_tostring(L, -1), names) : -1;
            if (v < 0) return luaL_error(L, "bad value for instrument field '%s'", key);
            *choice = v;
        } else {
            float lo, hi, v;
            float *p = sb_instr_param(&in, key, &lo, &hi);
            if (!p) return luaL_error(L, "unknown instrument field '%s'", key);
            if (!value_of(L, -1, &v)) return luaL_error(L, "instrument field '%s' must be a number", key);
            *p = v < lo ? lo : v > hi ? hi : v;
        }
        lua_pop(L, 1);
    }
    sb_audio_set_instr(track, &in);
    return 0;
}

static int l_param(lua_State *L) {
    int track = track_arg(L, 1);
    lua_pushboolean(L, sb_audio_set_param(track, luaL_checkstring(L, 2), (float)luaL_checknumber(L, 3)));
    return 1;
}

static int l_pattern(lua_State *L) {
    int track = track_arg(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    double length = luaL_checknumber(L, 3), quantum = luaL_optnumber(L, 4, 4);
    int n = (int)luaL_len(L, 2);
    luaL_argcheck(L, n <= SB_MAX_EVENTS, 2, "too many events");
    sb_event *ev = SDL_malloc(sizeof(sb_event) * (size_t)(n ? n : 1));
    for (int i = 0; i < n; i++) {
        lua_geti(L, 2, i + 1);
        lua_getfield(L, -1, "beat"); lua_getfield(L, -2, "note");
        lua_getfield(L, -3, "dur"); lua_getfield(L, -4, "vel");
        ev[i] = (sb_event){ lua_tonumber(L, -4), (float)luaL_optnumber(L, -2, 0.25),
                            (float)luaL_optnumber(L, -3, 60), (float)luaL_optnumber(L, -1, 0.8) };
        lua_pop(L, 5);
    }
    bool ok = sb_audio_set_pattern(track, ev, n, length, quantum);
    SDL_free(ev);
    lua_pushboolean(L, ok);
    return 1;
}

static int l_mute(lua_State *L) {
    sb_audio_set_mute(track_arg(L, 1), lua_toboolean(L, 2), luaL_optnumber(L, 3, 4));
    return 0;
}

/* arrangement(beats_per_bar, { { bars = 4, tracks = { 1, 3 } }, ... }) */
static int l_arrangement(lua_State *L) {
    double bpb = luaL_checknumber(L, 1);
    luaL_checktype(L, 2, LUA_TTABLE);
    int n = (int)luaL_len(L, 2);
    luaL_argcheck(L, n <= SB_MAX_SECTIONS, 2, "too many sections");
    int bars[SB_MAX_SECTIONS];
    uint32_t masks[SB_MAX_SECTIONS];
    for (int i = 0; i < n; i++) {
        lua_geti(L, 2, i + 1);
        luaL_checktype(L, -1, LUA_TTABLE);
        lua_getfield(L, -1, "bars");
        bars[i] = (int)lua_tointeger(L, -1);
        lua_getfield(L, -2, "tracks");
        masks[i] = 0;
        for (int k = 1, m = lua_istable(L, -1) ? (int)luaL_len(L, -1) : 0; k <= m; k++) {
            lua_geti(L, -1, k);
            lua_Integer id = lua_tointeger(L, -1);
            if (id >= 1 && id <= SB_MAX_TRACKS) masks[i] |= 1u << (id - 1);
            lua_pop(L, 1);
        }
        lua_pop(L, 3);
    }
    lua_pushboolean(L, sb_audio_set_arrangement(bpb, bars, masks, n));
    return 1;
}

static int l_clear(lua_State *L) {
    sb_audio_clear_track(track_arg(L, 1));
    return 0;
}

static int l_note(lua_State *L) {
    int track = track_arg(L, 1);
    lua_pushboolean(L, sb_audio_note(track, (float)luaL_checknumber(L, 2), (float)luaL_optnumber(L, 3, 0.8),
                                     (float)luaL_optnumber(L, 4, 0.25)));
    return 1;
}

static int l_tempo(lua_State *L) {
    if (!lua_isnoneornil(L, 1)) sb_audio_set_tempo((float)luaL_checknumber(L, 1));
    sb_audio_analysis a;
    sb_audio_analyze(&a);
    lua_pushnumber(L, a.bpm);
    return 1;
}

/* Returns the current beat and the 1-based arrangement section (nil without arrangement). */
static int l_beat(lua_State *L) {
    sb_audio_analysis a;
    sb_audio_analyze(&a);
    lua_pushnumber(L, a.beat);
    if (a.section < 0) lua_pushnil(L);
    else lua_pushinteger(L, a.section + 1);
    return 2;
}

static int l_seek(lua_State *L) { sb_audio_seek(luaL_checknumber(L, 1)); return 0; }
static int l_play(lua_State *L) { sb_audio_set_playing(lua_toboolean(L, 1)); return 0; }

static int l_master(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_getfield(L, 1, "gain"); lua_getfield(L, 1, "reverb_size");
    lua_getfield(L, 1, "reverb_decay"); lua_getfield(L, 1, "reverb_damp");
    sb_audio_set_master((float)luaL_optnumber(L, -4, 0.8), (float)luaL_optnumber(L, -3, 1.0),
                        (float)luaL_optnumber(L, -2, 0.8), (float)luaL_optnumber(L, -1, 0.4));
    return 0;
}

static int l_load_sample(lua_State *L) {
    char *path = sb_vfs_path(luaL_checkstring(L, 1));
    int id = path ? sb_audio_load_sample(path) : -1;
    SDL_free(path);
    if (id < 0) { luaL_pushfail(L); return 1; }
    lua_pushinteger(L, id);
    return 1;
}

static int l_analysis(lua_State *L) {
    sb_audio_analysis a;
    sb_audio_analyze(&a);
    lua_createtable(L, 0, 6);
    lua_pushnumber(L, a.master_rms); lua_setfield(L, -2, "rms");
    lua_pushnumber(L, a.master_peak); lua_setfield(L, -2, "peak");
    lua_pushnumber(L, a.beat); lua_setfield(L, -2, "beat");
    lua_pushnumber(L, a.bpm); lua_setfield(L, -2, "bpm");
    lua_createtable(L, SB_SPECTRUM_BANDS, 0);
    for (int i = 0; i < SB_SPECTRUM_BANDS; i++) { lua_pushnumber(L, a.bands[i]); lua_rawseti(L, -2, i + 1); }
    lua_setfield(L, -2, "bands");
    lua_createtable(L, SB_MAX_TRACKS, 0);
    for (int i = 0; i < SB_MAX_TRACKS; i++) { lua_pushnumber(L, a.track_rms[i]); lua_rawseti(L, -2, i + 1); }
    lua_setfield(L, -2, "tracks");
    return 1;
}

/* events([cursor]) -> notes played since cursor (default: the shared cursor), new cursor */
static int l_events(lua_State *L) {
    sb_note_log ev[SB_EVENT_LOG];
    unsigned own = (unsigned)luaL_optinteger(L, 1, 0);
    unsigned *cur = lua_isnoneornil(L, 1) ? &g_event_cursor : &own;
    int n = sb_audio_events(cur, ev, SB_EVENT_LOG);
    lua_createtable(L, n, 0);
    for (int i = 0; i < n; i++) {
        lua_createtable(L, 0, 4);
        lua_pushinteger(L, ev[i].track); lua_setfield(L, -2, "track");
        lua_pushnumber(L, ev[i].note); lua_setfield(L, -2, "note");
        lua_pushnumber(L, ev[i].vel); lua_setfield(L, -2, "vel");
        lua_pushnumber(L, ev[i].beat); lua_setfield(L, -2, "beat");
        lua_rawseti(L, -2, i + 1);
    }
    lua_pushinteger(L, *cur);
    return 2;
}

/* Renders seconds of audio offline (advancing the song) into <pref path>/exports/<name>.wav. */
static int l_export(lua_State *L) {
    const char *name = luaL_checkstring(L, 1);
    double seconds = luaL_checknumber(L, 2);
    luaL_argcheck(L, sb_vfs_is_safe(name) && !SDL_strchr(name, '/') && !SDL_strchr(name, '\\'), 1, "bad file name");
    luaL_argcheck(L, seconds > 0 && seconds <= 600, 2, "seconds must be in (0, 600]");
    char *dir = SDL_GetPrefPath("sonic_boom", "exports");
    char *path = NULL;
    SDL_asprintf(&path, "%s%s.wav", dir ? dir : "", name);
    SDL_free(dir);
    int frames = (int)(seconds * SB_RATE);
    float *buf = SDL_malloc(sizeof(float) * 2 * (size_t)frames);
    sb_audio_render(buf, frames);
    bool ok = sb_wav_write(path, buf, frames);
    SDL_free(buf);
    if (ok) {
        char *file = NULL;
        SDL_asprintf(&file, "%s.wav", name);
        sb_web_download(path, file); /* the browser's in-memory file system is not reachable by the player */
        SDL_free(file);
        lua_pushstring(L, path);
    }
    else luaL_pushfail(L);
    SDL_free(path);
    return 1;
}

void sb_audio_register_api(void) {
    static const luaL_Reg funcs[] = {
        { "instrument", l_instrument }, { "param", l_param }, { "pattern", l_pattern },
        { "mute", l_mute }, { "arrangement", l_arrangement }, { "clear", l_clear }, { "note", l_note }, { "tempo", l_tempo },
        { "beat", l_beat }, { "seek", l_seek }, { "play", l_play }, { "master", l_master },
        { "load_sample", l_load_sample }, { "analysis", l_analysis }, { "events", l_events },
        { "export", l_export }, { NULL, NULL },
    };
    sb_script_register("audio", funcs);
    g_event_cursor = 0;
}
