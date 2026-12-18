#ifndef SB_OVERLAY_H
#define SB_OVERLAY_H
/* 2D overlay in window pixels (top-left origin): colored rectangles and 8x8 bitmap text, queued by
   scripts during a frame and drawn on top of the finished image. */
#include <stdbool.h>

#define SB_OVERLAY_MAX_QUADS 16384

bool sb_overlay_init(void);
void sb_overlay_shutdown(void);
void sb_overlay_rect(float x, float y, float w, float h, const float rgba[4]);
/* Draws ASCII text scaled to scale * 8 pixels per glyph; returns the width in pixels. */
float sb_overlay_text(float x, float y, const char *s, float scale, const float rgba[4]);
int sb_overlay_count(void);
void sb_overlay_draw(int win_w, int win_h); /* draws and empties the queue */

#endif
