#include "render/gl.h"
#include <SDL3/SDL.h>

#ifdef __EMSCRIPTEN__
bool sb_gl_load(void) { return true; }
#else
#define SB_GL_DEFINE(ret, name, params) sb_pfn_##name sb_##name;
SB_GL_FUNCS(SB_GL_DEFINE)

bool sb_gl_load(void) {
    bool ok = true;
#define SB_GL_LOAD(ret, name, params) \
    sb_##name = (sb_pfn_##name)SDL_GL_GetProcAddress(#name); \
    if (!sb_##name) { SDL_LogError(SDL_LOG_CATEGORY_RENDER, "missing GL function %s", #name); ok = false; }
    SB_GL_FUNCS(SB_GL_LOAD)
    return ok;
}
#endif
