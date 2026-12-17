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

async function boot(browser, name, contextOptions) {
  const ctx = await browser.newContext(contextOptions);
  const page = await ctx.newPage();
  const logs = [];
  page.on('console', (m) => logs.push(m.text()));
  page.on('pageerror', (e) => logs.push('PAGEERROR ' + e.message));
  await page.goto(url);
  await page.waitForFunction(() => document.getElementById('status').style.display === 'none', null, { timeout: 30000 });
  await page.waitForTimeout(500);
  // shader build failures are logged as errors (and draw magenta), so the log check below covers them
  if (process.env.SB_SHOTS) await page.screenshot({ path: path.join(process.env.SB_SHOTS, name.replace(/ /g, '_') + '.png') });
  const started = logs.some((l) => l.includes('started on Emscripten'));
  const errors = logs.filter((l) => l.includes('PAGEERROR') || l.includes('ERROR'));
  console.log(`${started && !errors.length ? 'PASS' : 'FAIL'} ${name}`);
  if (!started || errors.length) { console.log(logs.join('\n')); process.exitCode = 1; }
  await ctx.close();
}

let url;
(async () => {
  const server = await serve();
  url = `http://localhost:${server.address().port}/`;
  const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
  try {
    await boot(browser, 'desktop boot', { viewport: { width: 960, height: 540 } });
    await boot(browser, 'mobile boot', { ...devices['Pixel 7'] });
  } finally {
    await browser.close();
    server.close();
  }
})().catch((e) => { console.error(e); process.exit(1); });
