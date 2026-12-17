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
