#ifndef SB_ARGS_H
#define SB_ARGS_H
#include <stdbool.h>

/* Command-line options. Strings point into argv. */
typedef struct sb_args {
    const char *data_dir;      /* --data DIR: override the data folder */
    const char *run_script;    /* --run FILE: run a Lua script (tests) as a coroutine */
    const char *lua_coverage;
    const char *user_dir;      /* --user DIR: writable folder for saved songs (default: SDL pref path) */
    const char *screenshot;    /* --screenshot FILE: save the last frame as PNG */  /* --lua-coverage FILE: write lcov of executed Lua lines */
    bool headless;
    bool audio;                /* --audio: open the audio device even when headless */             /* --headless: hidden window, fixed dt, no audio device */
    int frames;                /* --frames N: quit after N frames (0 = run forever) */
    int width, height;         /* --size WxH: window size */
} sb_args;

/* Parses argv. Returns false and writes a message to err on bad input. */
bool sb_args_parse(sb_args *out, int argc, char **argv, char *err, int err_len);

#endif
