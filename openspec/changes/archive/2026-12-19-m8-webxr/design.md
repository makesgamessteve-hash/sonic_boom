# Design

## Frame loop
SDL has no WebXR. `web/xr.js` requests the session on the button's click, then each XR frame writes the viewer pose, both eyes (view, projection, viewport), the framebuffer and both hands into one float array shared with C (layout in `src/xr/xr.h`) and calls `sb_xr_frame`, which runs a normal game frame. While a session is active the page's own frame loop skips, because on desktop Chrome both would run. The XR framebuffer object is registered in Emscripten's GL table so C can bind it by id.

## Rig
Poses arrive in the XR reference space (`local-floor`, falling back to `local`). The camera's position (the player's feet in VR) and yaw form the rig that turns them into world space, so walking and snap turning keep working through the same walker as on desktop.

## Rendering
Each eye runs the whole low-resolution pipeline into the shared internal targets, then post-processes into its viewport. The shadow map is drawn once per frame. The overlay is drawn into a 960x540 texture with premultiplied alpha and shown as a quad; `sb.gfx.screen()` reports the panel's size so all 2D UI lays out unchanged.

## Input
The laser reuses the touch widgets: a trigger press on the panel presses the widget under the laser pixel, a held trigger drags sliders, and a press elsewhere selects a machine or closes a menu.

## Tests
`sb.test.xr` fills the shared array like a headset with side-by-side eyes, so the stereo path and the controls are covered natively. The browser bridge is checked in Playwright with a fake `navigator.xr`.

## Shortcuts
- shortcut: the panel is always vertical and turns only to face the head; tilt it with the wrist if the wrist panel is hard to read on a real headset.
- shortcut: not tried on a real Quest from this environment; frame rate and comfort settings need a check on the device.
