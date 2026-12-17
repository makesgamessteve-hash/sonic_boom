# Proposal

## Why
Sonic Boom has no code yet. Every later milestone needs a portable C build, a place for loose assets next to the binary, tests with an enforced coverage gate, and a web build that is published on every push to `main`. Setting this up first means platform regressions are caught from day one instead of at the end.

## What Changes
- CMake build for the C core engine with SDL3 and Lua 5.4 fetched at pinned versions; native builds for Linux, Windows, and macOS, plus a WebAssembly build via Emscripten.
- A minimal executable that opens a window with an OpenGL (desktop 3.3 core / WebGL2) context, runs a Lua entry script from `data/scripts/`, and clears the screen.
- A `data/` folder copied next to the binary (desktop) or deployed as loose files (web).
- C unit tests (utest.h), Lua tests run by the engine, line coverage for C (gcovr) and Lua (engine hook + luac listing), with a 95% gate.
- GitHub Actions CI on every push to `main`: build + test on all three desktop OSes, web build + browser smoke test, coverage gate, `openspec validate`, and deploy to GitHub Pages.
- Repository hygiene: README with the Pages link at the top, MIT license for code, CC BY 4.0 for assets, third-party notices, AGENTS.md (ponytail rules), Claude Code plugin settings.

## Capabilities

### New Capabilities
- `build-deploy`: how the game is built for each platform and published to the web.
- `asset-layout`: where the engine finds its assets and scripts at runtime.
- `quality-gates`: test and coverage requirements every change must meet.

### Modified Capabilities
None.

## Impact
New repository content only: CMake, `src/`, `data/`, `tests/`, `tools/`, `web/`, `.github/workflows/`. External dependencies: SDL3 (zlib), Lua 5.4 (MIT), utest.h (Unlicense), font8x8 (public domain).
