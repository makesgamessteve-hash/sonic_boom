#ifndef SB_SHADER_H
#define SB_SHADER_H
#include <stdbool.h>
#include "render/gl.h"

/* Compiles a program from source (the GLSL version header is prepended). Returns 0 and fills err on failure. */
GLuint sb_shader_compile(const char *vs, const char *fs, char *err, int err_len);

/* Program built from data/assets/shaders/<vs>.vert and <fs>.frag, compiled on first use and
   recompiled when either file changes (the last good program stays in use if the edit fails). */
GLuint sb_shader_get(const char *vs, const char *fs);
void sb_shader_check_reload(void);
void sb_shader_shutdown(void);

#endif
