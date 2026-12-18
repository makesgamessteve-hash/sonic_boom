// Fetches the loose files listed in data/manifest.json into the virtual file system
// before main() runs, so assets stay replaceable on the web server.
Module.preRun = Module.preRun || [];
Module.preRun.push(function () {
  addRunDependency('sb-data');
  const mkdirs = (path) => {
    let dir = '';
    for (const part of path.split('/').slice(0, -1)) {
      dir += '/' + part;
      try { FS.mkdir(dir); } catch (e) { /* already exists */ }
    }
  };
  fetch('data/manifest.json')
    .then((r) => r.json())
    .then((files) => Promise.all(files.map((f) =>
      fetch('data/' + encodeURI(f))
        .then((r) => { if (!r.ok) throw new Error('missing ' + f); return r.arrayBuffer(); })
        .then((buf) => { mkdirs('data/' + f); FS.writeFile('/data/' + f, new Uint8Array(buf)); }))))
    .then(() => removeRunDependency('sb-data'))
    .catch((e) => { console.error(e); if (Module.setStatus) Module.setStatus('Failed to load data: ' + e.message); });
});

// Saved songs: the user folder /user lives in IndexedDB and is loaded before main() runs.
Module.preRun.push(function () {
  addRunDependency('sb-user');
  FS.mkdir('/user');
  FS.mount(IDBFS, {}, '/user');
  FS.syncfs(true, (err) => {
    if (err) console.error('cannot load saved songs: ' + err);
    removeRunDependency('sb-user');
  });
});

// Browser services called from src/core/web.c.
Module.sbWeb = (function () {
  let imported = null; // name of the last imported song, until the game takes it
  let typed = '';      // text typed on the phone keyboard, until the game takes it ('\b' = backspace)
  let syncing = false, again = false, wantKeys = false;

  function persist() {
    if (syncing) { again = true; return; }
    syncing = true;
    FS.syncfs(false, (err) => {
      if (err) console.error('cannot save: ' + err);
      syncing = false;
      if (again) { again = false; persist(); }
    });
  }

  function save(bytes, name, type) {
    const a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([bytes], { type: type || 'application/octet-stream' }));
    a.download = name;
    document.body.appendChild(a);
    a.click();
    setTimeout(() => { URL.revokeObjectURL(a.href); a.remove(); }, 1000);
  }

  function download(path, name) {
    try { save(FS.readFile(path), name); return true; } catch (e) { console.error(e); return false; }
  }

  // Files under dir as { 'rel/path': Uint8Array }.
  function walk(dir, prefix, out) {
    let names;
    try { names = FS.readdir(dir); } catch (e) { return out; }
    for (const n of names) {
      if (n === '.' || n === '..') continue;
      const p = dir + '/' + n;
      if (FS.isDir(FS.stat(p).mode)) walk(p, prefix + n + '/', out);
      else out[prefix + n] = FS.readFile(p);
    }
    return out;
  }

  const CRC = new Uint32Array(256).map((_, n) => {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1;
    return c >>> 0;
  });
  function crc32(b) {
    let c = 0xFFFFFFFF;
    for (let i = 0; i < b.length; i++) c = CRC[(c ^ b[i]) & 0xFF] ^ (c >>> 8);
    return (c ^ 0xFFFFFFFF) >>> 0;
  }

  // A zip with stored (uncompressed) entries: songs are small text and a few samples.
  function zip(files) {
    const enc = new TextEncoder(), parts = [], central = [];
    let offset = 0;
    for (const [name, data] of Object.entries(files)) {
      const n = enc.encode(name), crc = crc32(data);
      const head = (sig, extra) => {
        const h = new DataView(new ArrayBuffer(extra));
        h.setUint32(0, sig, true);
        return h;
      };
      const local = head(0x04034b50, 30);
      local.setUint16(4, 20, true); local.setUint32(14, crc, true);
      local.setUint32(18, data.length, true); local.setUint32(22, data.length, true);
      local.setUint16(26, n.length, true);
      const dir = head(0x02014b50, 46);
      dir.setUint16(4, 20, true); dir.setUint16(6, 20, true); dir.setUint32(16, crc, true);
      dir.setUint32(20, data.length, true); dir.setUint32(24, data.length, true);
      dir.setUint16(28, n.length, true); dir.setUint32(42, offset, true);
      parts.push(new Uint8Array(local.buffer), n, data);
      central.push(new Uint8Array(dir.buffer), n);
      offset += 30 + n.length + data.length;
    }
    const size = central.reduce((s, p) => s + p.length, 0);
    const end = new DataView(new ArrayBuffer(22));
    end.setUint32(0, 0x06054b50, true);
    end.setUint16(8, central.length / 2, true); end.setUint16(10, central.length / 2, true);
    end.setUint32(12, size, true); end.setUint32(16, offset, true);
    return new Blob([...parts, ...central, new Uint8Array(end.buffer)]);
  }

  // Reads a zip's entries (stored or deflated) as { name: Uint8Array }.
  async function unzip(buf) {
    const v = new DataView(buf), out = {};
    let e = buf.byteLength - 22;
    while (e >= 0 && v.getUint32(e, true) !== 0x06054b50) e--;
    if (e < 0) throw new Error('not a zip file');
    let p = v.getUint32(e + 16, true);
    for (let i = v.getUint16(e + 10, true); i > 0; i--) {
      const method = v.getUint16(p + 10, true), size = v.getUint32(p + 20, true);
      const nlen = v.getUint16(p + 28, true), skip = nlen + v.getUint16(p + 30, true) + v.getUint16(p + 32, true);
      const name = new TextDecoder().decode(new Uint8Array(buf, p + 46, nlen));
      const at = v.getUint32(p + 42, true);
      const start = at + 30 + v.getUint16(at + 26, true) + v.getUint16(at + 28, true);
      const raw = new Uint8Array(buf, start, size);
      if (!name.endsWith('/')) {
        if (method === 0) out[name] = raw.slice();
        else if (method === 8) out[name] = new Uint8Array(await new Response(
          new Blob([raw]).stream().pipeThrough(new DecompressionStream('deflate-raw'))).arrayBuffer());
        else throw new Error('unsupported zip compression in ' + name);
      }
      p += 46 + skip;
    }
    return out;
  }

  function exportSong(name, data, user) {
    const files = walk(data + '/songs/' + name, '', {});
    Object.assign(files, walk(user + '/songs/' + name, '', {})); // saved changes win
    if (!Object.keys(files).length) return false;
    save(zip(Object.fromEntries(Object.entries(files).map(([k, b]) => [name + '/' + k, b]))), name + '.zip', 'application/zip');
    return true;
  }

  // Unpacks a picked .zip (a song folder) or .lua (a song file) into user/songs/<name>/.
  async function unpack(file, user) {
    const base = file.name.replace(/\.(zip|lua)$/i, '').replace(/[^\w-]/g, '_') || 'imported';
    let files;
    if (/\.lua$/i.test(file.name)) files = { 'song.lua': new Uint8Array(await file.arrayBuffer()) };
    else {
      files = await unzip(await file.arrayBuffer());
      const names = Object.keys(files), top = names[0] && names[0].split('/')[0] + '/';
      if (top && names.every((n) => n.startsWith(top))) // strip the song's own folder
        files = Object.fromEntries(names.map((n) => [n.slice(top.length), files[n]]));
    }
    if (!files['song.lua']) throw new Error(file.name + ' has no song.lua');
    for (const [rel, bytes] of Object.entries(files)) {
      if (rel.split('/').some((p) => p === '..' || p === '') || rel.startsWith('/')) throw new Error('bad path ' + rel);
      let dir = user;
      for (const part of ('songs/' + base + '/' + rel).split('/').slice(0, -1)) {
        dir += '/' + part;
        try { FS.mkdir(dir); } catch (e) { /* exists */ }
      }
      FS.writeFile(user + '/songs/' + base + '/' + rel, bytes);
    }
    persist();
    imported = base;
  }

  function importSong(user) {
    const input = document.createElement('input');
    input.type = 'file';
    input.accept = '.zip,.lua';
    input.onchange = () => {
      if (input.files[0]) unpack(input.files[0], user).catch((e) => console.error('import failed: ' + e.message));
    };
    input.click();
  }

  function take(which) {
    let s;
    if (which === 0) { s = imported; imported = null; return s; }
    s = typed; typed = '';
    return s || null;
  }

  // The phone keyboard types into a hidden text field; a space sentinel lets backspace be seen.
  function keyboard(on) {
    let k = document.getElementById('sb-keys');
    if (!k) {
      k = document.createElement('textarea');
      k.id = 'sb-keys';
      k.setAttribute('autocapitalize', 'off'); k.setAttribute('autocorrect', 'off'); k.spellcheck = false;
      k.style.cssText = 'position:fixed;left:0;bottom:0;width:1px;height:1px;opacity:0;border:0;padding:0';
      k.value = ' ';
      k.addEventListener('input', () => {
        if (k.value.length < 1) typed += '\b';
        else typed += k.value.slice(1);
        k.value = ' ';
        k.setSelectionRange(1, 1);
      });
      document.body.appendChild(k);
      document.addEventListener('touchend', () => {
        if (wantKeys && document.activeElement !== k) { k.focus(); k.setSelectionRange(1, 1); }
      });
    }
    // phones only open the keyboard from a real tap, so a wanted keyboard opens on the next touch
    wantKeys = on;
    if (on) { k.focus(); k.setSelectionRange(1, 1); } else k.blur();
  }

  return { persist, download, exportSong, importSong, take, keyboard, zip, unzip };
})();
