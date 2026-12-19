#ifndef SB_XR_H
#define SB_XR_H
/* WebXR state for one frame, written by web/xr.js (or sb.test.xr) in the XR reference space.
   Positions in that space are made world positions by the rig: the camera's position and yaw. */
#include <stdbool.h>
#include "render/math3d.h"

enum {
    SB_XR_ACTIVE = 0, SB_XR_EYES = 1, SB_XR_FBO = 2,
    SB_XR_EYE0 = 8, SB_XR_EYE_SIZE = 36,  /* per eye: view (16), projection (16), viewport x y w h */
    SB_XR_HEAD = 80,                      /* head pose (16) */
    SB_XR_HAND0 = 96, SB_XR_HAND_SIZE = 48, /* per hand (left, right): connected, trigger, squeeze, stick x, stick y,
                                              a, b, stick press, grip pose (16), aim pose (16) */
    SB_XR_FLOATS = 192
};

extern float sb_xr_state[SB_XR_FLOATS];
extern bool sb_xr_in_frame; /* true while the headset's frame loop runs a game frame */

bool sb_xr_active(void);
sb_mat4 sb_xr_rig(void);
/* World view and projection matrices, viewports and target framebuffer of the eyes; returns the
   number of eyes (0 when no XR session runs). */
int sb_xr_views(sb_mat4 view[2], sb_mat4 proj[2], int viewport[2][4], unsigned *fbo);
void sb_xr_init(void);          /* web: offers "Enter VR" when the browser supports it */
void sb_xr_register_api(void);  /* sb.xr */
void sb_xr_register_test_api(void); /* sb.test.xr: a pretend headset for tests */

#endif
