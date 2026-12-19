// Web smoke test: serves a web build folder and checks it boots in Chromium.
// usage: node smoke.js <build/web>
const http = require('http');
const fs = require('fs');
const path = require('path');
const { chromium, devices } = require('playwright');

const root = path.resolve(process.argv[2] || 'build/web');
const types = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm', '.json': 'application/json' };

function serve() {
  const server = http.createServer((req, res) => {
    const file = path.join(root, decodeURIComponent(req.url.split('?')[0]).replace(/\/$/, '/index.html'));
    if (!file.startsWith(root) || !fs.existsSync(file)) { res.writeHead(404); res.end(); return; }
    res.writeHead(200, { 'Content-Type': types[path.extname(file)] || 'application/octet-stream' });
    fs.createReadStream(file).pipe(res);
  });
  return new Promise((ok) => server.listen(0, () => ok(server)));
}

async function open(page) {
  await page.goto(url);
  await page.waitForFunction(() => document.getElementById('status').style.display === 'none', null, { timeout: 30000 });
  await page.waitForTimeout(500);
}

function check(name, ok, logs) {
  console.log(`${ok ? 'PASS' : 'FAIL'} ${name}`);
  if (!ok) { console.log(logs.join('\n')); process.exitCode = 1; }
}

const until = async (fn, ms = 10000) => {
  for (let t = 0; t < ms; t += 100) { if (await fn()) return true; await new Promise((r) => setTimeout(r, 100)); }
  return false;
};

async function boot(browser, name, contextOptions, extra, init) {
  const ctx = await browser.newContext({ ...contextOptions, acceptDownloads: true });
  if (init) await ctx.addInitScript(init);
  const page = await ctx.newPage();
  const logs = [];
  page.on('console', (m) => logs.push(m.text()));
  page.on('pageerror', (e) => logs.push('PAGEERROR ' + e.message));
  await open(page);
  // shader build failures are logged as errors (and draw magenta), so the log check below covers them
  if (process.env.SB_SHOTS) await page.screenshot({ path: path.join(process.env.SB_SHOTS, name.replace(/ /g, '_') + '.png') });
  const started = logs.some((l) => l.includes('started on Emscripten'));
  const errors = logs.filter((l) => l.includes('PAGEERROR') || l.includes('ERROR'));
  console.log(`${started && !errors.length ? 'PASS' : 'FAIL'} ${name}`);
  if (!started || errors.length) { console.log(logs.join('\n')); process.exitCode = 1; }
  if (extra) await extra(page, logs);
  await ctx.close();
}

// Songs survive a reload (IndexedDB), and download as a zip that imports as a new song.
async function saves(page, logs) {
  await page.click('canvas');
  await page.keyboard.press('Escape');
  await page.keyboard.press('m');
  await page.keyboard.press('6'); // New song, after the five shipped songs
  const made = await until(() => logs.some((l) => l.includes('playing songs/song-1/song.lua')));
  await page.waitForTimeout(1000); // IndexedDB write
  await open(page);
  const kept = await page.evaluate(() => Module.FS.analyzePath('/user/songs/song-1/song.lua').exists);
  check('song saved across reload', made && kept, logs);

  const [download] = await Promise.all([page.waitForEvent('download'),
    page.evaluate(() => Module.sbWeb.exportSong('ember', '/data', '/user'))]);
  const zip = path.join(require('os').tmpdir(), 'sb-mysong.zip');
  await download.saveAs(zip);
  const [chooser] = await Promise.all([page.waitForEvent('filechooser'),
    page.evaluate(() => Module.sbWeb.importSong('/user'))]);
  await chooser.setFiles(zip);
  const imported = await until(() => logs.some((l) => l.includes('playing songs/sb-mysong/song.lua')));
  const text = await page.evaluate(() => Module.FS.readFile('/user/songs/sb-mysong/song.lua', { encoding: 'utf8' }));
  check('song zip download and import', download.suggestedFilename() === 'ember.zip' && imported && text.includes('"Ember"'), logs);
}

// A phone starts in touch mode with the light tier, and real touches reach the game.
async function touches(page, logs) {
  const on = logs.some((l) => l.includes('touch controls on'));
  await page.touchscreen.tap(300, 300);
  const touched = await until(() => logs.some((l) => l.includes('first touch')), 3000);
  check('touch controls', on && touched, logs);
}

// A pretend headset (no WebXR in headless Chromium): "Enter VR" starts a session whose frames drive
// the game, and "Exit VR" hands the loop back to the page.
function fakeXR() {
  const m = (y) => new Float32Array([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, y, 0, 1]);
  const proj = new Float32Array([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1.0005, -1, 0, 0, -0.20005, 0]);
  window.XRWebGLLayer = class {
    constructor(s, gl) { this.framebuffer = null; this.w = gl.drawingBufferWidth; this.h = gl.drawingBufferHeight; }
    getViewport(v) { return { x: v.eye === 'left' ? 0 : this.w / 2, y: 0, width: this.w / 2, height: this.h }; }
  };
  const view = (eye) => ({ eye, transform: { inverse: { matrix: m(-1.6) } }, projectionMatrix: proj });
  const pose = { transform: { matrix: m(1.6) }, views: [view('left'), view('right')] };
  const frame = { getViewerPose: () => pose, getPose: () => ({ transform: { matrix: m(1.2) } }) };
  class Session extends EventTarget {
    constructor() {
      super();
      this.renderState = {};
      this.inputSources = [{ handedness: 'right', targetRaySpace: {}, gripSpace: {},
        gamepad: { buttons: [{ value: 0 }, { value: 0 }], axes: [0, 0, 0, 0] } }];
    }
    updateRenderState(s) { Object.assign(this.renderState, s); }
    requestReferenceSpace() { return Promise.resolve({}); }
    requestAnimationFrame(cb) { if (!this.ended) setTimeout(() => { window.xrFrames = (window.xrFrames || 0) + 1; cb(0, frame); }, 16); }
    end() { this.ended = true; this.dispatchEvent(new Event('end')); return Promise.resolve(); }
  }
  WebGL2RenderingContext.prototype.makeXRCompatible = () => Promise.resolve(); // no real device to bind
  Object.defineProperty(navigator, 'xr', { configurable: true, value: {
    isSessionSupported: () => Promise.resolve(true),
    requestSession: () => Promise.resolve(new Session()),
  } });
}

async function vr(page, logs) {
  await page.waitForSelector('#sb-vr', { state: 'visible', timeout: 5000 });
  await page.click('#sb-vr');
  const on = await until(() => logs.some((l) => l.includes('vr on')));
  const frames = await page.evaluate(() => new Promise((r) => setTimeout(() => r(window.xrFrames || 0), 1000)));
  if (process.env.SB_SHOTS) await page.screenshot({ path: path.join(process.env.SB_SHOTS, 'vr_session.png') });
  await page.click('#sb-vr');
  const off = await until(() => logs.some((l) => l.includes('vr off')));
  const errors = logs.filter((l) => l.includes('PAGEERROR') || l.includes('ERROR') || l.includes('cannot start VR'));
  check('vr session (emulated headset)', logs.some((l) => l.includes('xr session started')) && on && frames > 10 && off && !errors.length, logs);
}

let url;
(async () => {
  const server = await serve();
  url = `http://localhost:${server.address().port}/`;
  const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
  try {
    await boot(browser, 'desktop boot', { viewport: { width: 960, height: 540 } }, saves);
    await boot(browser, 'mobile boot', { ...devices['Pixel 7'] }, touches);
    await boot(browser, 'vr boot', { viewport: { width: 960, height: 540 } }, vr, fakeXR);
  } finally {
    await browser.close();
    server.close();
  }
})().catch((e) => { console.error(e); process.exit(1); });
