# Sonic Boom

**▶ Play in your browser: https://makesgamessteve-hash.github.io/sonic_boom/**

Sonic Boom is a first-person game that is also a live-coding music environment. The world *is* the song:
every instrument is a machine standing in a low-resolution, realistically lit landscape. Walk up to a
machine to edit its Lua code, turn its knobs, or build new instruments, and the music keeps playing while
you change it.

**⬇ Desktop downloads (Windows, Linux, macOS):** [Releases](https://github.com/makesgamessteve-hash/sonic_boom/releases). Unzip and run `sonic_boom`; the `data/` folder next to it holds every script, song, model and sound.

New here? Press **M** and load **tutorial**: the song file teaches the game while it plays (Tab shows its code).

See [`PLAN.md`](PLAN.md) for the concept and [`openspec/`](openspec/) for the specifications.

## Platforms
Windows, Linux, macOS (OpenGL 3.3), and the web (WebGL2 and WebXR). The web version switches to
touch controls on mobile devices.

## Layout
| Folder | Contents |
|---|---|
| `src/` | C core engine (SDL3, OpenGL, Lua host) |
| `data/` | everything the game loads at runtime: Lua scripts, songs, art, sounds. Copied next to the executable; edit it freely. |
| `tests/` | C unit tests, Lua and game tests, web tests |
| `tools/` | build and coverage helpers; generators for the shipped samples and voxel models |
| `openspec/` | specifications and change proposals |

## Building
Requirements: CMake ≥ 3.24, a C11 compiler, Python 3, and on Linux the X11/GL/ALSA development headers.
SDL3 and Lua are downloaded at configure time.

```bash
cmake --preset release && cmake --build --preset release
./build/release/sonic_boom
```

Web build (needs the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html)):

```bash
cmake --preset web && cmake --build --preset web
```

Run the tests with coverage (Linux):

```bash
cmake --preset coverage && cmake --build --preset coverage
(cd build/coverage && xvfb-run -a ctest --output-on-failure)
python3 tools/coverage.py build/coverage
```

### Command-line options
| Option | Meaning |
|---|---|
| `--data DIR` | use another data folder |
| `--headless` | hidden window, fixed time step (tests) |
| `--run FILE` | run a Lua test script inside the game |
| `--lua-coverage FILE` | write Lua line coverage (lcov) |
| `--frames N` | quit after N frames |
| `--size WxH` | window size |
| `--screenshot FILE` | save the last frame as PNG (with `--frames`) |
| `--user DIR` | folder for saved songs and edits (default: your user data folder) |

## Controls
Click into the window to look around with the mouse, Escape to release it. WASD or arrow keys walk, Shift runs, Space jumps. A gamepad works too (left stick walks, right stick looks, A jumps). O opens the settings, where you can remap the keys.

### Live coding
| Key | Action |
|---|---|
| aim at a machine | shows its track and knobs |
| mouse wheel / D-pad up, down | turn the selected knob (written into the song after a short pause) |
| Q | select the next knob |
| Tab | edit the song code at the aimed track; Ctrl+S (Cmd+S) saves and plays it, Esc closes |
| B | build a machine in front of you |
| M | songs: load, new, save as copy, add section, export WAV, revert, settings |
| O | settings |

### Settings and accessibility
Volume, look speed, graphics quality, key remapping, **subtitles** (names the instruments you can hear and where they are, e.g. `[kick ^] [hat >]`, and announces sections) and **less flashing** (no camera shake, dim shockwaves, softer flashes). Settings are saved in your user folder.

### Songs and content
Shipped songs: `tutorial` (start here), `ember`, `tidepool`, `foundry`, `lanterns`. Instruments can play WAV samples (`preset("sampler", { sample = "assets/sounds/my.wav" })`), and machine looks can be built from voxel model files in `data/assets/models/` (plain Lua; see `tools/gen_models.py`).

### Touch (phones and tablets)
Left half of the screen: a movement stick. Right half: drag to look, tap a machine to select it. The buttons along the bottom open the code, the step grid (tap steps on and off; "finer" doubles the steps), the build palette and the song menu. Knobs of the selected machine are sliders. In the code view, tap to place the cursor and press "keys" (then tap once more) for the phone keyboard. Phones use a lighter graphics setting.

### VR (Meta Quest browser, or desktop Chrome with a headset)
Open the web version and press **Enter VR** (top right; it only shows when the browser supports VR).

| Control | Action |
|---|---|
| left stick | walk where you look |
| right stick | turn in 30° steps |
| right laser + trigger | select a machine, press panel buttons, drag sliders |
| right squeeze + twist | turn the selected knob (clockwise = up) |
| A / B | next knob / open or close the code (a keyboard appears under it) |
| X / Y | build palette / songs |

The overlay floats above your left wrist, and in front of you while a menu or the code is open.

### Saving on the web
Songs you change in the browser are kept in the browser's storage (IndexedDB) and survive reloads. The song menu can download a song as a `.zip` and import a `.zip` or a single `.lua` file. Exported WAVs download.

Your changes are saved in the user folder, never in `data/`, so "revert" brings back the original. You can also edit a song in any text editor: the game reloads it when the file changes. A song with an error keeps the last good version playing and marks the broken machine with black smoke.

## License
- Code: [MIT](LICENSE)
- Art, sounds, and songs: [CC BY 4.0](LICENSE-ASSETS); see [`data/CREDITS.md`](data/CREDITS.md)
- Third-party components: [THIRD_PARTY.md](THIRD_PARTY.md)
