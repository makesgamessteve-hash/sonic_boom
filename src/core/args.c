#include "core/args.h"
#include <SDL3/SDL.h>

static bool need_value(int i, int argc, const char *opt, char *err, int err_len) {
    if (i + 1 < argc) return true;
    SDL_snprintf(err, err_len, "%s needs a value", opt);
    return false;
}

bool sb_args_parse(sb_args *out, int argc, char **argv, char *err, int err_len) {
    *out = (sb_args){ .width = 1280, .height = 720 };
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (SDL_strcmp(a, "--headless") == 0) {
            out->headless = true;
        } else if (SDL_strcmp(a, "--audio") == 0) {
            out->audio = true;
        } else if (SDL_strcmp(a, "--data") == 0) {
            if (!need_value(i, argc, a, err, err_len)) return false;
            out->data_dir = argv[++i];
        } else if (SDL_strcmp(a, "--run") == 0) {
            if (!need_value(i, argc, a, err, err_len)) return false;
            out->run_script = argv[++i];
        } else if (SDL_strcmp(a, "--lua-coverage") == 0) {
            if (!need_value(i, argc, a, err, err_len)) return false;
            out->lua_coverage = argv[++i];
        } else if (SDL_strcmp(a, "--user") == 0) {
            if (!need_value(i, argc, a, err, err_len)) return false;
            out->user_dir = argv[++i];
        } else if (SDL_strcmp(a, "--screenshot") == 0) {
            if (!need_value(i, argc, a, err, err_len)) return false;
            out->screenshot = argv[++i];
        } else if (SDL_strcmp(a, "--frames") == 0) {
            if (!need_value(i, argc, a, err, err_len)) return false;
            out->frames = SDL_atoi(argv[++i]);
            if (out->frames <= 0) { SDL_snprintf(err, err_len, "--frames must be > 0"); return false; }
        } else if (SDL_strcmp(a, "--size") == 0) {
            if (!need_value(i, argc, a, err, err_len)) return false;
            if (SDL_sscanf(argv[++i], "%dx%d", &out->width, &out->height) != 2 ||
                out->width <= 0 || out->height <= 0) {
                SDL_snprintf(err, err_len, "--size expects WxH");
                return false;
            }
        } else {
            SDL_snprintf(err, err_len, "unknown option: %s", a);
            return false;
        }
    }
    return true;
}
