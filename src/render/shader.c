#include "render/shader.h"
#include "core/vfs.h"
#include <SDL3/SDL.h>

#define MAX_PROGRAMS 32

static struct {
    char vs[32], fs[32];
    GLuint prog;
    int64_t vs_time, fs_time;
} progs[MAX_PROGRAMS];

static GLuint compile_stage(GLenum type, const char *src, char *err, int err_len) {
    GLuint s = glCreateShader(type);
    const char *parts[2] = { SB_GLSL_HEADER, src };
    glShaderSource(s, 2, parts, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(s, err_len, NULL, err);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint sb_shader_compile(const char *vs_src, const char *fs_src, char *err, int err_len) {
    err[0] = 0;
    GLuint vs = compile_stage(GL_VERTEX_SHADER, vs_src, err, err_len);
    if (!vs) return 0;
    GLuint fs = compile_stage(GL_FRAGMENT_SHADER, fs_src, err, err_len);
    if (!fs) { glDeleteShader(vs); return 0; }
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(p, err_len, NULL, err);
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

static bool build(int i) {
    char vpath[64], fpath[64], err[2048];
    SDL_snprintf(vpath, sizeof vpath, "assets/shaders/%s.vert", progs[i].vs);
    SDL_snprintf(fpath, sizeof fpath, "assets/shaders/%s.frag", progs[i].fs);
    progs[i].vs_time = sb_vfs_mtime(vpath);
    progs[i].fs_time = sb_vfs_mtime(fpath);
    char *vs = sb_vfs_read(vpath, NULL), *fs = sb_vfs_read(fpath, NULL);
    GLuint p = vs && fs ? sb_shader_compile(vs, fs, err, sizeof err) : 0;
    SDL_free(vs);
    SDL_free(fs);
    if (!p) {
        SDL_LogError(SDL_LOG_CATEGORY_RENDER, "shader %s/%s: %s", progs[i].vs, progs[i].fs, vs && fs ? err : "missing file");
        return false;
    }
    if (progs[i].prog) glDeleteProgram(progs[i].prog);
    progs[i].prog = p;
    return true;
}

GLuint sb_shader_get(const char *vs, const char *fs) {
    int free_slot = -1;
    for (int i = 0; i < MAX_PROGRAMS; i++) {
        if (!progs[i].vs[0]) { if (free_slot < 0) free_slot = i; continue; }
        if (SDL_strcmp(progs[i].vs, vs) == 0 && SDL_strcmp(progs[i].fs, fs) == 0) return progs[i].prog;
    }
    if (free_slot < 0) return 0;
    SDL_strlcpy(progs[free_slot].vs, vs, sizeof progs[0].vs);
    SDL_strlcpy(progs[free_slot].fs, fs, sizeof progs[0].fs);
    build(free_slot);
    return progs[free_slot].prog;
}

void sb_shader_check_reload(void) {
    for (int i = 0; i < MAX_PROGRAMS; i++) {
        if (!progs[i].vs[0]) continue;
        char vpath[64], fpath[64];
        SDL_snprintf(vpath, sizeof vpath, "assets/shaders/%s.vert", progs[i].vs);
        SDL_snprintf(fpath, sizeof fpath, "assets/shaders/%s.frag", progs[i].fs);
        if (sb_vfs_mtime(vpath) != progs[i].vs_time || sb_vfs_mtime(fpath) != progs[i].fs_time) {
            if (build(i)) SDL_Log("reloaded shader %s/%s", progs[i].vs, progs[i].fs);
        }
    }
}

void sb_shader_shutdown(void) {
    for (int i = 0; i < MAX_PROGRAMS; i++)
        if (progs[i].prog) glDeleteProgram(progs[i].prog);
    SDL_zeroa(progs);
}
