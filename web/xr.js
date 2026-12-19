// WebXR bridge (an Emscripten JS library): offers "Enter VR", runs the headset's frame loop, writes
// each frame's poses into the C state array (layout in src/xr/xr.h) and calls _sb_xr_frame().
addToLibrary({
  sb_xr_setup__deps: ['$GL'],
  sb_xr_setup: function (state) {
    if (!navigator.xr) return;
    const EYE0 = 8, EYE = 36, HEAD = 80, HAND0 = 96, HAND = 48;
    let session = null;
    const button = document.createElement('button');
    button.id = 'sb-vr';
    button.textContent = 'Enter VR';
    button.style.cssText = 'position:fixed;right:12px;top:12px;padding:10px 16px;font:16px monospace;' +
      'background:#2a1d40;color:#e8d8ff;border:1px solid #8a70c0;border-radius:6px;display:none;z-index:2';
    document.body.appendChild(button);
    navigator.xr.isSessionSupported('immersive-vr').then((ok) => { if (ok) button.style.display = 'block'; });

    const put = (at, m) => HEAPF32.set(m, (state >> 2) + at);
    const set = (at, v) => { HEAPF32[(state >> 2) + at] = v; };

    function framebuffer(layer) {
      const fb = layer.framebuffer;
      if (!fb) return 0; // null: the canvas itself
      if (!fb.name) { const id = GL.getNewId(GL.framebuffers); fb.name = id; GL.framebuffers[id] = fb; }
      return fb.name;
    }

    async function start() {
      session = await navigator.xr.requestSession('immersive-vr', { optionalFeatures: ['local-floor'] });
      const gl = GL.currentContext.GLctx;
      if (gl.makeXRCompatible) await gl.makeXRCompatible();
      session.updateRenderState({ baseLayer: new XRWebGLLayer(session, gl) });
      let space;
      try { space = await session.requestReferenceSpace('local-floor'); } catch (e) { space = await session.requestReferenceSpace('local'); }
      button.textContent = 'Exit VR';
      console.log('xr session started');
      session.addEventListener('end', () => {
        HEAPF32.fill(0, state >> 2, (state >> 2) + 192);
        session = null;
        button.textContent = 'Enter VR';
        console.log('xr session ended');
      });
      const frame = (t, xf) => {
        if (!session) return;
        session.requestAnimationFrame(frame);
        const pose = xf.getViewerPose(space);
        if (!pose) return;
        const layer = session.renderState.baseLayer;
        set(0, 1); set(1, Math.min(2, pose.views.length)); set(2, framebuffer(layer));
        pose.views.slice(0, 2).forEach((v, i) => {
          const vp = layer.getViewport(v), at = EYE0 + i * EYE;
          put(at, v.transform.inverse.matrix);
          put(at + 16, v.projectionMatrix);
          put(at + 32, [vp.x, vp.y, vp.width, vp.height]);
        });
        put(HEAD, pose.transform.matrix);
        for (let h = 0; h < 2; h++) set(HAND0 + h * HAND, 0);
        for (const src of session.inputSources) {
          const h = src.handedness === 'left' ? 0 : src.handedness === 'right' ? 1 : -1;
          const aim = h >= 0 && xf.getPose(src.targetRaySpace, space);
          if (!aim) continue;
          const grip = (src.gripSpace && xf.getPose(src.gripSpace, space)) || aim;
          const gp = src.gamepad, b = (i) => (gp && gp.buttons[i] ? gp.buttons[i].value : 0);
          const ax = (i) => (gp && gp.axes.length > i ? gp.axes[i] : 0);
          const at = HAND0 + h * HAND;
          // xr-standard mapping: 0 trigger, 1 squeeze, 3 stick press, 4 A/X, 5 B/Y; axes 2, 3 stick
          put(at, [1, b(0), b(1), ax(2), ax(3), b(4), b(5), b(3)]);
          put(at + 8, grip.transform.matrix);
          put(at + 24, aim.transform.matrix);
        }
        _sb_xr_frame();
      };
      session.requestAnimationFrame(frame);
    }

    button.addEventListener('click', () => {
      if (session) session.end();
      else start().catch((e) => console.error('cannot start VR: ' + e.message));
    });
  },
});
