# Tasks

## 1. Repository
- [x] 1.1 Add README (Pages link first), LICENSE (MIT), LICENSE-ASSETS (CC BY 4.0), THIRD_PARTY.md, AGENTS.md/CLAUDE.md with ponytail rules, .claude/settings.json; verify files exist
- [x] 1.2 Initialize OpenSpec; verify `openspec validate --all --strict` passes

## 2. Build
- [x] 2.1 CMake project fetching SDL3 and Lua; verify `cmake --preset debug && cmake --build` succeeds on Linux
- [x] 2.2 Minimal app: window, GL context, clear color, run `data/scripts/main.lua`; verify by running the binary headless under Xvfb
- [x] 2.3 Copy `data/` beside the binary; verify the build directory contains `data/scripts/main.lua`
- [x] 2.4 Emscripten preset + shell + manifest loader; verify the page boots in Playwright

## 3. Tests and coverage
- [x] 3.1 utest.h unit tests for args and data path handling; verify `ctest` passes
- [x] 3.2 Lua test runner and Lua coverage tool; verify coverage report is produced
- [x] 3.3 Coverage script enforcing 95% for C and Lua; verify it fails when the threshold is raised above the measured value

## 4. CI/CD
- [x] 4.1 GitHub Actions: Linux (tests + coverage + openspec), Windows, macOS, Web (+ Playwright), deploy to Pages; verify the run is green on `main`
