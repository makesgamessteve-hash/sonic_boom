# Design

## Context
Empty repository. Targets: Windows, Linux, macOS, Web (WebGL2), later WebXR. CI runners have no GPU.

## Goals / Non-Goals
**Goals:** one CMake project for all targets; deterministic, headless-capable tests; coverage gates from the first commit.
**Non-Goals:** rendering features, audio, gameplay (later milestones); release packaging (M9).

## Decisions
- **Dependencies via CMake FetchContent at pinned tags** (SDL3 `release-3.4.8`, Lua `v5.4.8`). Lua has no CMake build, so its `.c` files (minus `lua.c`, `onelua.c`, `ltests.c`) form a static library; `luac.c` builds a separate `sb_luac` tool used only for Lua coverage. Alternative (git submodules / vendoring) rejected: more files in the repo, same pinning.
- **SDL3 main callbacks** (`SDL_AppInit/Iterate/Event/Quit`): one loop that works natively and under Emscripten without `emscripten_set_main_loop` special-casing.
- **Own tiny GL loader** (X-macro list + `SDL_GL_GetProcAddress`) instead of glad: no generator step, only the functions the engine uses. On the web, `GLES3/gl3.h` is used directly.
- **Shader dialect:** shaders are written without `#version`; the engine prepends `#version 330 core` or `#version 300 es` + precision.
- **GL tests in CI** use Xvfb + Mesa llvmpipe on Linux. Windows/macOS run tests labelled `nogl` only.
- **Lua coverage:** the engine's line hook records hits per chunk; `tools/lua_coverage.py` gets executable lines from `sb_luac -l -l -p` and computes the percentage. More accurate than a regex heuristic and needs no extra dependency.
- **Web assets:** `tools/gen_manifest.py` writes `data/manifest.json`; a pre-js fetches every listed file into the Emscripten FS before `main`. `shortcut: loads all files up front, switch to lazy loading once data/ exceeds ~20 MB`.
- **Single CI workflow** with a final `deploy` job that needs every other job, so Pages only updates when everything is green.

## Risks / Trade-offs
- [Pinned SDL3 may lag fixes] → bump tag deliberately in its own change.
- [llvmpipe differs from real GPUs] → golden image comparisons use tolerances; real-GPU checks are manual.
- [GitHub Pages cannot send COOP/COEP headers] → the web build is single-threaded (no pthreads).
