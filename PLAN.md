# Sonic Boom — Concept & Implementation Plan (DRAFT, awaiting approval)

> Status: proposal only. Nothing is implemented until approved.
> Assumptions marked **[Q n]** depend on the clarifying questions at the end; the plan uses the recommended answer for each.

---

## 1. Concept

**Sonic Boom is a first-person world that *is* the song.**
Every instrument is a physical machine standing in a low-resolution, realistically lit landscape. Walk up to a machine and you can open its code, turn its knobs, or rewire it. The music keeps playing while you edit: you are always performing.

### 1.1 Core metaphor
| Music concept | World representation |
|---|---|
| Song | An island / landscape that grows as the song grows |
| Section (intro, verse, drop, …) | A *region* of the land (biome); the playhead travels through regions like a sun moving across the sky |
| Track (instrument + pattern) | A **machine**: voxel structure + 3D model + sprites, placed in the world |
| Note events | Visible pulses on the machine: light flashes, fire bursts, water ripples, smoke puffs |
| Instrument parameters | Physical knobs, faders, and levers on the machine (also editable in code) |
| Effects (reverb, delay, distortion) | Atmosphere: reverb → fog density/depth, delay → echoing light rings, distortion → heat haze and fire |
| Harmony / key / tempo | Sky color, light temperature, and wind/water speed |
| Loudness / spectrum | Global light intensity, bloom, and camera shake on the kick ("sonic boom" shockwave) |

### 1.2 Player verbs
1. **Walk** (first person: WASD/mouse, gamepad, touch twin-stick, XR teleport/smooth locomotion).
2. **Inspect**: look at a machine to see its name, live waveform, and parameters.
3. **Tune**: grab a knob and turn it (mouse drag / trigger / touch slider). The value is written back into the script.
4. **Code**: open the in-world terminal for the machine and edit its Lua live. Hot reload happens on save, on the next bar boundary, so it never glitches. Errors are shown on the machine (smoking and sparking) and never crash the song.
5. **Build**: place a new machine from a palette (synth, drum, sampler, FX unit) and it appears with a default pattern.
6. **Extend**: add a new section, which raises new land at the edge of the world.
7. **Record/export**: save the song (a set of Lua files) and render a WAV.

### 1.3 Look: "realistic, through a low-resolution lens"
- The internal render target is small (default 480×270, scalable: 320×180 up to 640×360) and is upscaled with nearest-neighbor filtering, so pixels stay crisp.
- Inside that small frame the lighting is modern: HDR, PBR-lite materials, shadow-mapped sun and point lights, volumetric fog with light shafts, SSAO, soft particles, bloom, and ACES tonemapping.
- Optional "lens" stage: ordered dithering, palette quantization, slight barrel distortion, chromatic aberration, and vignette. Each one can be toggled.
- Mixed media: voxel terrain and structures, glTF meshes, and billboard sprites for foliage, particles, and pixel-art details.

### 1.4 Modes
- **Jam** (default): live editing while music plays.
- **Listen**: editing UI hidden, camera free; good for performing or showing a song.
- **Tutorial song**: a guided path through a prebuilt song that teaches each verb.

---

## 2. Technical architecture

### 2.1 Layering
```
┌────────────────────────────────────────────────────────────┐
│ Lua game layer  (scripts/ — editable, hot‑reloaded)        │
│  game rules, player, machines, music→visual mappings,      │
│  UI layouts, song DSL, instrument definitions, tests       │
├────────────────────────────────────────────────────────────┤
│ Lua API bindings (sb.*)  — thin, documented, versioned     │
├────────────────────────────────────────────────────────────┤
│ C core engine (src/)                                       │
│  platform · vfs · input · audio(DSP+sequencer) · render    │
│  voxel · particles · physics‑lite · text/editor · xr       │
├────────────────────────────────────────────────────────────┤
│ SDL3 · OpenGL 3.3 core / GLES 3.0 / WebGL2 · Lua 5.4       │
└────────────────────────────────────────────────────────────┘
```
Rule: **C owns anything real-time or per-pixel/per-sample. Lua owns everything that describes behavior or content.** Lua never runs on the audio thread. It sends commands through a lock-free ring buffer, and the audio thread sends analysis data back.

### 2.2 Dependencies (minimal, all permissive)
| Dep | Why | License |
|---|---|---|
| SDL3 | window, input, audio, touch, gamepad | zlib |
| Lua 5.4 (vendored source) | scripting; LuaJIT is ruled out because it can't target WASM | MIT |
| glad (generated, vendored) | GL loader for desktop | MIT/PD |
| stb_image, stb_truetype, stb_vorbis | textures, fonts, OGG samples | PD/MIT |
| cgltf | glTF model loading | MIT |
| utest.h (single header) | C unit tests | Unlicense |

No other libraries: DSP, math, voxel meshing, particles, and the editor are small and written in-house (ponytail: native first, nothing speculative). Dependencies are fetched with CMake `FetchContent` pinned to exact tags, or vendored under `third_party/` with license files.

### 2.3 Repository layout
```
sonic_boom/
├─ README.md               ← GitHub Pages link at top
├─ LICENSE                 ← MIT (code)
├─ LICENSE-ASSETS          ← CC BY 4.0 (art, sounds, songs)
├─ THIRD_PARTY.md
├─ AGENTS.md / CLAUDE.md   ← ponytail rules + project conventions
├─ .claude/settings.json   ← ponytail plugin enabled for Claude Code
├─ openspec/               ← OpenSpec project, specs/, changes/
├─ CMakeLists.txt, CMakePresets.json
├─ src/
│  ├─ core/    (platform, log, arena, vfs, time, rng, hotreload, math)
│  ├─ input/   (actions, kbm, gamepad, touch, xr controllers)
│  ├─ audio/   (dsp/, graph, voice, sequencer, clock, analysis, wav)
│  ├─ script/  (lua host, sandbox, bindings/*.c)
│  ├─ render/  (gl, shader, mesh, texture, lowres, lighting, shadow,
│  │            fog, particles, water, voxel, sprite, post, text)
│  ├─ world/   (scene graph‑lite, chunks, collision)
│  ├─ ui/      (text editor, widgets, touch overlay)
│  ├─ xr/      (webxr bridge C side) + web/xr.js
│  └─ main.c
├─ tests/
│  ├─ unit/        (C unit tests, one file per module)
│  ├─ lua/         (Lua unit tests run inside the engine)
│  ├─ game/        (automated game tests: scripted scenarios)
│  ├─ golden/      (reference images + audio feature files)
│  └─ web/         (Playwright: web, touch, WebXR-emulated)
├─ data/   ← copied next to the binary at build/install time
│  ├─ assets/{shaders,textures,models,voxels,sprites,fonts,sounds}
│  ├─ scripts/{game,instruments,visuals,ui,lib}
│  └─ songs/{tutorial,demo_*}
├─ web/   (shell.html, touch css, service worker, manifest)
└─ .github/workflows/{ci.yml,pages.yml,release.yml}
```

### 2.4 Assets live beside the binary
- On desktop, the engine finds `data/` through `SDL_GetBasePath()`. It can be overridden with `--data <dir>`. User content (saved songs, settings) goes to `SDL_GetPrefPath()`, and an `--portable` flag keeps it next to the binary.
- Nothing is embedded in the executable. A release zip contains `sonic_boom(.exe)` + `data/` + licenses.
- On the web, `data/` is deployed as **loose files** on GitHub Pages alongside `index.html`/`.wasm`. A generated `manifest.json` lists them, and the engine fetches them into the Emscripten virtual FS at startup (with lazy loading for big assets). Users can edit or replace them in a fork without rebuilding the wasm. Saved songs go to IndexedDB (IDBFS) and can be exported/imported as `.zip`. **[Q 8]**

### 2.5 Audio engine (C)
- SDL3 audio stream at 48 kHz, stereo float, block size 256.
- **DSP nodes:** oscillators (band-limited saw/square/tri via PolyBLEP, sine, wavetable, FM operator, noise), state-variable filter (LP/HP/BP/notch), ADSR, LFO, sampler (WAV/OGG with loop points), delay, plate/FDN reverb, distortion/waveshaper, bitcrusher, chorus, compressor/limiter on master.
- **Instrument = small node graph**, described in Lua and compiled to a flat C structure (no Lua in the audio thread). Polyphonic voice allocator with voice stealing.
- **Sequencer:** sample-accurate scheduler driven by a musical clock (BPM, swing, time signature). Patterns are compiled from Lua into event lists. Edits are quantized to the next bar (or beat or immediately, configurable).
- **Analysis for visuals:** per-track RMS/peak, note-on events, 8-band spectrum from an FFT of the master bus, and beat phase. Published at 60 Hz through a triple buffer.
- **Spatialization [Q 3]:** by default the "studio mix" is unaffected by where you stand. An optional "spatial mix" adds distance attenuation and equal-power panning.
- **Offline render:** the same graph can be rendered faster than realtime to WAV, which serves both export and tests.
- **Web:** GitHub Pages can't send COOP/COEP headers, so `SharedArrayBuffer`/pthreads aren't available. The web build runs the synth single-threaded from the main loop with ~60 ms of lookahead fed into SDL's audio stream. Desktop uses SDL's audio thread. One code path, two drivers.

### 2.6 Music scripting (Lua song DSL, sketch)
```lua
-- songs/demo_ember/song.lua
song { bpm = 124, key = "D minor", sections = { "intro", "build", "drop" } }

instrument "ember_bass" {
  osc    = { saw(), saw{detune = 0.07} },
  filter = lowpass { cutoff = knob(380, 40, 4000), q = 0.8 },
  env    = adsr(0.005, 0.12, 0.6, 0.18),
  fx     = { distortion { drive = knob(0.3) } },
}

track "bass" {
  instrument = "ember_bass",
  at         = vec3(12, 0, -4),          -- where the machine stands
  look       = "furnace",                 -- visual preset (scripts/visuals/furnace.lua)
  pattern    = p"d1 ~ d1 f1 | a0 ~ ~ c1", -- mini-notation, 1 bar per |
  sections   = { "build", "drop" },
}

on_note("bass", function(ev, machine)
  machine:burst("fire", ev.velocity)       -- visual reaction, editable
end)
```
- Mini-notation (`p"..."`) supports rests, subdivisions `[a b]`, repeats `a*2`, chords `<c e g>`, and randomness `?`. It is parsed in Lua (pure, unit-testable) and compiled to events in C.
- `knob(default, min, max)` puts a physical knob on the machine. Turning it in-world rewrites the literal in the source file, so code and world stay in sync.

### 2.7 Renderer (C, GL 3.3 core ≈ GLES 3.0 ≈ WebGL2)
A single GLSL dialect is shared through a small preamble (`#version 330 core` / `300 es`). Features stay within the WebGL2 baseline (+ `EXT_color_buffer_float`, with a fallback).

Pipeline (all at the low internal resolution):
1. **Shadow pass:** two cascades for the sun, plus up to four cube-shadow point lights (fires) at low resolution.
2. **G-buffer (deferred):** albedo, normal, material, emissive. At 480×270, a deferred renderer with dozens of lights is cheap.
3. **SSAO** (8-tap, blurred).
4. **Lighting:** sun + point lights + hemispherical ambient, PBR-lite (GGX).
5. **Volumetric fog:** per-pixel raymarch (12–24 steps), sampling the shadow map for light shafts. Density is driven by reverb and by section.
6. **Forward transparent pass:** water (Gerstner waves, screen-space refraction, planar/SSR reflection), soft particles (fire, smoke, sparks, dust), and sprites.
7. **Post:** bloom → ACES tonemap → optional palette/dither/lens → nearest upscale to the window/eye.

Subsystems:
- **Voxels:** 32³ chunks, greedy meshing with per-vertex AO, palette materials (emissive allowed). Loaded from MagicaVoxel `.vox`, which is a CC-friendly source format, and editable at runtime.
- **Particles:** CPU-simulated (WebGL2 has no compute shaders) in SoA layout, ~20k budget. Fire uses procedural noise flipbooks and emits light. Smoke is lit by the sun and darkened by self-shadow approximation.
- **Sprites:** camera-facing and axis-aligned billboards, with an atlas.
- **Text:** bitmap font atlas used for the in-world code editor and HUD.
- **Quality tiers:** high, medium, and mobile. The tier sets internal resolution, shadow size, fog steps, and particle budget, and is auto-selected on mobile/XR.

### 2.8 Live coding UX
- **In-world terminal:** a text editor rendered onto a screen mesh on the machine (or as a full-screen overlay on small displays). It has Lua syntax highlighting, undo/redo, and inline error markers.
- **External editor:** the engine watches `data/scripts` and song folders, so you can edit in VS Code and the world updates on the next bar. **[Q 2]**
- **Safety:** each script reload runs in a protected call with an instruction-count hook (no infinite loops). On failure the previous version keeps playing, and the machine shows the error.
- **Touch:** code editing on a phone is impractical. Touch devices get a parameter and pattern-grid UI (knobs, step sequencer) that edits the same Lua source, and the code view is read-only plus small edits with the OS keyboard.

### 2.9 Input
An action-mapping layer (`move`, `look`, `interact`, `grab`, `menu`, …) is fed by keyboard/mouse, gamepad, touch, and XR controllers. Bindings are defined in `scripts/game/input.lua`.
- **Touch detection on web:** the first touch event, or `matchMedia('(pointer: coarse)')`. Touch gets a left virtual stick, right-side swipe to look, a tap to interact, and a context button bar.

### 2.10 WebXR
- SDL3 has no WebXR support, so a small `web/xr.js` Emscripten JS library calls `navigator.xr.requestSession('immersive-vr')`. It binds the canvas WebGL2 context via `XRWebGLLayer` and calls back into C once per XR frame with pose, view/projection matrices per eye, and controller state.
- C renders the low-resolution pipeline **per eye** into the XR framebuffer viewports, with lower internal resolution and fewer fog steps to hold 72–90 Hz.
- Interaction: laser pointer + trigger to grab knobs, thumbstick locomotion or teleport, and a wrist menu. Code editing in VR uses a floating panel with a virtual keyboard. The parameter UI is the primary interface there.
- An "Enter VR" button is shown only when `navigator.xr.isSessionSupported` says yes. Target: Meta Quest Browser plus desktop Chrome with a headset. **[Q 7]**

### 2.11 Determinism (needed for game tests)
- The simulation uses a fixed timestep (120 Hz) separate from rendering, and a seeded RNG everywhere.
- The audio clock is the master time source. In `--headless` mode audio is rendered offline, and the simulation steps in lockstep with it, so runs are reproducible.

---

## 3. Quality: OpenSpec, tests, coverage, ponytail

### 3.1 OpenSpec
- `openspec init` sets up `openspec/project.md` (conventions, stack, constraints).
- **Capabilities (specs):** `platform`, `vfs-assets`, `scripting`, `audio-engine`, `sequencer`, `song-dsl`, `renderer`, `atmosphere`, `voxels`, `machines`, `live-editor`, `input-touch`, `webxr`, `persistence`, `build-deploy`.
- Every milestone feature starts as an **OpenSpec change** (`proposal.md`, `tasks.md`, spec deltas with scenarios). It is implemented against its scenarios, validated with `openspec validate --strict`, and archived when it ships.
- Spec scenarios map 1:1 to tests: each `#### Scenario:` gets a unit or game test that references it by ID.

### 3.2 Unit tests and coverage (≥ 95%) **[Q 6]**
- **C:** utest.h, one test executable per module plus one aggregate. Coverage comes from GCC `--coverage` + `gcovr` on the Linux build. **CI fails below 95% line coverage**, and branch coverage is reported.
  - GL code is covered too: CI runs the tests against Mesa **llvmpipe** (software GL via EGL surfaceless/Xvfb), and SDL runs with `SDL_AUDIO_DRIVER=dummy`.
  - The only exclusions are code that cannot compile on Linux (`#ifdef __EMSCRIPTEN__` / Windows / macOS glue). These blocks are kept tiny and are tested by the web tests and the platform CI jobs instead.
- **Lua:** a tiny built-in test runner (`scripts/lib/test.lua`, no busted dependency) runs inside the engine via `sonic_boom --test-lua`. Coverage comes from a debug-hook line counter in the engine, which writes an lcov file. **95% gate** on `data/scripts`.
- **Audio tests:** offline render compared on features (RMS per band, onset times, pitch), with tolerances. Results are not compared bit-exactly, because float results differ across compilers.

### 3.3 Automated game tests
- **Scenario scripts** in `tests/game/*.lua` drive the real game through a test API:
  ```lua
  test("tuning a knob changes the filter", function(g)
    g:load_song("songs/demo_ember")
    g:walk_to("bass"); g:look_at("bass.knob.cutoff")
    g:drag(0, -120)                          -- simulated mouse
    g:wait_bars(1)
    expect(g:track_param("bass", "cutoff")).to_be_greater(380)
    expect(g:audio_band("bass", "high")).to_increase()
    g:screenshot_matches("golden/bass_knob_turned.png", 0.02)
  end)
  ```
- They run headless (`--headless --test-game`), with software GL, offline audio, and the fixed timestep, so they are deterministic.
- **Golden images** are compared with a perceptual tolerance and regenerated with `--update-golden`. Failures upload diff images as CI artifacts.
- **Input replays:** recorded `.sbreplay` files of real play sessions are replayed in CI and must not crash or diverge.
- **Web tests (Playwright + Chromium):** load the Pages build locally, check boot, audio context start after a gesture, and save/load via IDBFS. Pixel 7 device emulation exercises the **touch controls**. **WebXR** is smoke-tested with the WebXR emulator/polyfill (session start, per-eye render, controller ray).
- **Performance budget tests:** frame-time counters in headless runs. CI warns, rather than fails, when a scene exceeds its budget.

### 3.4 ponytail
- Commit `AGENTS.md` (ponytail rules + project conventions) and enable the ponytail Claude Code plugin in `.claude/settings.json` (marketplace `DietrichGebert/ponytail`), so every agent session on the repo uses it. **[Q 10]**
- **Process:** each OpenSpec change gets a `/ponytail-review` pass before it is pushed, and `/ponytail-audit` runs at each milestone end. `shortcut:` comments are tracked with `/ponytail-debt`.
- **Philosophy applied:** smallest dependency set, no speculative abstractions, and validation and error handling are never cut.

### 3.5 CI/CD (GitHub Actions, main branch only)
- `ci.yml` (on push to `main`):
  - Linux: build, unit + Lua + game tests, coverage gate, and `openspec validate`.
  - Windows (MSVC) and macOS (clang, GL 4.1 core profile): build + unit tests.
  - Emscripten: build + Playwright web/touch/XR-emulated tests.
- `pages.yml`: on green `main`, deploy `index.html` + `.wasm` + `.js` + loose `data/` to **GitHub Pages** (Actions-based Pages; I'll enable it via the API, or you enable it in repo settings).
- `release.yml`: on tag `v*`, publish zips for win-x64, linux-x64, and macos-universal, each with `data/` and licenses.
- Since everything goes to `main` directly (no PRs), I run the full test suite locally before every push. Failing CI on `main` is fixed immediately, before any other work.
- README starts with: `**▶ Play in your browser: https://makesgamessteve-hash.github.io/sonic_boom/**`

### 3.6 Licensing
- Code: MIT (`LICENSE`). Art, sounds, and example songs: CC BY 4.0 (`LICENSE-ASSETS` + `data/assets/CREDITS.md` with per-asset attribution).
- Third-party licenses are listed in `THIRD_PARTY.md` and shipped in release zips.
- **[Q 5]:** whether third-party CC0/CC-BY assets are allowed.

---

## 4. Milestones

Each milestone = one or more OpenSpec changes, tests ≥ 95%, game tests green, ponytail review, deployed web build.

| # | Milestone | Deliverables | Playable result |
|---|---|---|---|
| **M0** | Bootstrap | README with Pages link, licenses, OpenSpec init + project.md, AGENTS.md/ponytail, CMake + presets, utest + coverage gate, Lua test runner, CI matrix (4 platforms), Pages deploy | Web page shows a clear-color canvas; CI is green everywhere |
| **M1** | Engine core | platform/SDL3 loop, fixed timestep, vfs + data/ resolution, logging, Lua host + sandbox + hot reload, input action layer, headless/test modes, replay recorder | Window with a Lua-driven debug overlay; edits to scripts reload live |
| **M2** | Sound | DSP nodes, instrument graphs, voice allocation, clock + sequencer, mini-notation parser, song DSL, offline WAV render, analysis bus, audio tests | `sonic_boom --render songs/demo_ember out.wav` produces music; the demo plays in-app |
| **M3** | Low-res world | GL abstraction, shader hot reload, low-res target + upscale, FP camera + collision, glTF meshes, sprites, voxel chunks + greedy meshing, deferred lighting, sun + point shadows, SSAO, tonemap | Walk around a lit voxel island at 480×270 |
| **M4** | Atmosphere | volumetric fog + light shafts, fire, smoke, sparks, water, bloom, lens/dither options, quality tiers | The "realistic through a low-res lens" look is complete |
| **M5** | Music ↔ world | machines (visual presets in Lua), note/analysis-driven reactions, sky/fog/light driven by song, sections → regions, the "sonic boom" kick shockwave | The world visibly performs the demo song |
| **M6** | Live coding | in-world editor, error visualization, knobs ↔ source sync, place-machine palette, add section/extend land, save/load songs, external-editor hot reload, WAV export | Compose and extend a song entirely in-game (desktop) |
| **M7** | Web & touch | loose-file asset loader, IDBFS saves, zip import/export, touch controls + touch param/pattern UI, mobile quality tier, Playwright touch tests | Fully playable on phone/tablet browsers |
| **M8** | WebXR | xr.js bridge, stereo render path, controllers, laser/knob grabbing, VR locomotion, wrist menu, XR emulator tests | Play on Quest in the browser |
| **M9** | Content & polish | tutorial song, 3 demo songs, CC BY 4.0 art set (voxel models, sprites, textures, samples), settings menu, accessibility (remap, subtitles for audio cues, reduced flashing), release zips | Release v1.0 |

Order rationale: sound (M2) comes before graphics (M3) because the song is the core of the game and the visuals react to it. Web and Pages are live from M0, so platform regressions are caught early rather than at M7.

### 4.1 Key risks & mitigations
| Risk | Mitigation |
|---|---|
| Audio glitches on web without threads | lookahead buffer, cheap DSP, mobile tier reduces voices; optional COOP/COEP service-worker shim evaluated later |
| WebXR frame rate with volumetrics | per-eye low internal res, fog steps halved, particle budget cut in XR tier |
| 95% coverage on GL/platform code | software GL in CI; platform-specific code isolated in tiny files; test API designed in from M1 |
| macOS OpenGL deprecation | stay on GL 4.1-compatible 3.3 core subset; Metal not planned (out of scope) |
| Live-code errors killing the session | pcall + instruction hook + keep-last-good version + bar-quantized swaps |
| Scope (this is a big game) | Each milestone is shippable on its own; M6 completes the core loop on desktop |
| Direct pushes to main | full local test run before each push; fix-forward policy on red CI |

---

## 5. Clarifying questions

1. **Music model:** loop/pattern-based live coding (Strudel/Sonic-Pi style) **plus** a section arrangement, as planned? Or a linear DAW-like timeline?
2. **Code editing:** both the in-world editor **and** an external editor with hot reload (recommended)? Or in-world only?
3. **Mixing:** a fixed studio mix by default with optional spatial audio (recommended)? Or spatial positional audio as the default experience?
4. **Sound sources:** synthesis plus user-supplied samples (WAV/OGG) (recommended)? Or synthesis only?
5. **Art:** should I create all art myself (procedural textures, MagicaVoxel models, pixel sprites, synthesized samples, all CC BY 4.0)? May I also include third-party CC0/CC-BY assets with attribution? Or will you supply art?
6. **Coverage scope:** does the 95% gate apply to **both** the C engine and the Lua scripts, measured as line coverage (recommended, with branch coverage reported)?
7. **Hardware targets:** is the WebGL2 / GL 3.3 baseline OK? Is Meta Quest (browser) the main WebXR headset? Any minimum mobile device you care about?
8. **Web assets:** loose files on Pages fetched at startup (recommended, stays moddable)? Or a single Emscripten `.data` package (faster load, but bundled)?
9. **Sharing & multiplayer:** is collaborative or networked jamming out of scope for v1 (recommended)? Should songs be shareable as zip files or URLs?
10. **ponytail:** OK to commit `AGENTS.md` and enable the ponytail Claude Code plugin in `.claude/settings.json`? Which intensity (`lite` / `full` / `ultra`; I'd use `full`)?
