#include "render/overlay.h"
#include "render/gl.h"
#include "render/shader.h"
#include "core/vfs.h"
#include <SDL3/SDL.h>

#define FLOATS 12 /* per quad: rect x y w h, glyph u0 (-1 = solid) and pad, rgba, pad */

static struct {
    GLuint vao, vbo, font;
    float q[SB_OVERLAY_MAX_QUADS * FLOATS];
    int n;
} O;

/* Parses assets/fonts/font8x8.txt (128 glyphs of 8 hex rows) into a 1024x8 one-channel atlas. */
static void load_font(void) {
    static unsigned char px[8 * 1024];
    SDL_memset(px, 0, sizeof px);
    char *src = sb_vfs_read("assets/fonts/font8x8.txt", NULL);
    int glyph = 0;
    for (char *line = src; line && *line && glyph < 128;) {
        char *next = SDL_strchr(line, '\n');
        if (next) *next = 0;
        if (line[0] != '#' && line[0]) {
            char *p = line;
            for (int row = 0; row < 8; row++) {
                unsigned bits = (unsigned)SDL_strtoul(p, &p, 16);
                for (int b = 0; b < 8; b++) px[row * 1024 + glyph * 8 + b] = (bits >> b & 1) ? 255 : 0;
            }
            glyph++;
        }
        line = next ? next + 1 : NULL;
    }
    SDL_free(src);
    glGenTextures(1, &O.font);
    glBindTexture(GL_TEXTURE_2D, O.font);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 1024, 8, 0, GL_RED, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

bool sb_overlay_init(void) {
    SDL_zero(O);
    load_font();
    glGenVertexArrays(1, &O.vao);
    glBindVertexArray(O.vao);
    glGenBuffers(1, &O.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, O.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof O.q, NULL, GL_DYNAMIC_DRAW);
    for (GLuint a = 0; a < 3; a++) {
        glEnableVertexAttribArray(a);
        glVertexAttribPointer(a, 4, GL_FLOAT, GL_FALSE, sizeof(float) * FLOATS, (void *)(sizeof(float) * 4 * a));
        glVertexAttribDivisor(a, 1);
    }
    glBindVertexArray(0);
    return true;
}

void sb_overlay_shutdown(void) {
    glDeleteVertexArrays(1, &O.vao);
    glDeleteBuffers(1, &O.vbo);
    glDeleteTextures(1, &O.font);
    O.n = 0;
}

static void quad(float x, float y, float w, float h, float glyph, const float c[4]) {
    if (O.n == SB_OVERLAY_MAX_QUADS) return;
    float *q = &O.q[O.n++ * FLOATS];
    q[0] = x; q[1] = y; q[2] = w; q[3] = h;
    q[4] = glyph; q[5] = q[6] = q[7] = 0;
    SDL_memcpy(&q[8], c, sizeof(float) * 4);
}

void sb_overlay_rect(float x, float y, float w, float h, const float rgba[4]) { quad(x, y, w, h, -1, rgba); }

float sb_overlay_text(float x, float y, const char *s, float scale, const float rgba[4]) {
    float size = 8 * scale, x0 = x;
    for (; *s; s++) {
        unsigned char ch = (unsigned char)*s;
        if ((ch & 0xC0) == 0x80) continue; /* UTF-8 continuation byte: one '?' per non-ASCII character */
        if (ch != ' ') quad(x, y, size, size, ch < 128 ? ch : '?', rgba);
        x += size;
    }
    return x - x0;
}

int sb_overlay_count(void) { return O.n; }

void sb_overlay_draw(int win_w, int win_h) {
    GLuint p = sb_shader_get("overlay", "overlay");
    if (O.n && p) {
        glEnable(GL_BLEND);
        /* premultiplied alpha in the target, so an XR panel texture blends right over the world */
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(p);
        glUniform2f(glGetUniformLocation(p, "u_screen"), (float)win_w, (float)win_h);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, O.font);
        glUniform1i(glGetUniformLocation(p, "u_font"), 0);
        glBindVertexArray(O.vao);
        glBindBuffer(GL_ARRAY_BUFFER, O.vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(sizeof(float) * FLOATS * (size_t)O.n), O.q);
        glDrawArraysInstanced(GL_TRIANGLES, 0, 6, O.n);
        glBindVertexArray(0);
        glDisable(GL_BLEND);
    }
    O.n = 0;
}
