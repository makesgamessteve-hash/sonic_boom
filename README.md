# Sonic Boom

**▶ Play in your browser: https://makesgamessteve-hash.github.io/sonic_boom/**

Sonic Boom is a first-person game that is also a live-coding music environment. The world *is* the song:
every instrument is a machine standing in a low-resolution, realistically lit landscape. Walk up to a
machine to edit its Lua code, turn its knobs, or build new instruments, and the music keeps playing while
you change it.

> Status: early development. See [`PLAN.md`](PLAN.md) for the concept and roadmap, and
> [`openspec/`](openspec/) for the specifications.

## Platforms
Windows, Linux, macOS (OpenGL 3.3), and the web (WebGL2, WebXR planned). The web version switches to
touch controls on mobile devices.

## Layout
| Folder | Contents |
|---|---|
| `src/` | C core engine (SDL3, OpenGL, Lua host) |
| `data/` | everything the game loads at runtime: Lua scripts, songs, art, sounds. Copied next to the executable; edit it freely. |
| `tests/` | C unit tests, Lua and game tests, web tests |
| `tools/` | build and coverage helpers |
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
Click into the window to look around with the mouse, Escape to release it. WASD or arrow keys walk, Shift runs, Space jumps. A gamepad works too (left stick walks, right stick looks, A jumps). Edit `data/scripts/game/input.lua` to change the bindings.

### Live coding
| Key | Action |
|---|---|
| aim at a machine | shows its track and knobs |
| mouse wheel / D-pad up, down | turn the selected knob (written into the song after a short pause) |
| Q | select the next knob |
| Tab | edit the song code at the aimed track; Ctrl+S (Cmd+S) saves and plays it, Esc closes |
| B | build a machine in front of you |
| M | songs: load, new, save as copy, add section, export WAV, revert |

Your changes are saved in the user folder, never in `data/`, so "revert" brings back the original. You can also edit a song in any text editor: the game reloads it when the file changes. A song with an error keeps the last good version playing and marks the broken machine with black smoke.

## License
- Code: [MIT](LICENSE)
- Art, sounds, and songs: [CC BY 4.0](LICENSE-ASSETS); see [`data/CREDITS.md`](data/CREDITS.md)
- Third-party components: [THIRD_PARTY.md](THIRD_PARTY.md)
