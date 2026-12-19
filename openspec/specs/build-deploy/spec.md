# build-deploy Specification

## Purpose

Defines how Sonic Boom is built for desktop and web and how each build is published, so that every platform stays working on every push.

## Requirements

### Requirement: Desktop builds
The project SHALL build a native executable from a single CMake project on Linux, Windows, and macOS without manual dependency installation beyond a C compiler, CMake, and system graphics/audio headers.

#### Scenario: CI builds every desktop platform
- **WHEN** a commit is pushed to `main`
- **THEN** CI builds the executable on Linux, Windows, and macOS and runs the unit tests on each

### Requirement: Web build
The project SHALL build a WebAssembly version with Emscripten that runs in browsers supporting WebGL2.

#### Scenario: Web build boots in a browser
- **WHEN** the web build is opened in Chromium
- **THEN** the canvas is rendered and the Lua entry script reports that it started

### Requirement: GitHub Pages deployment
Every successful CI run on `main` SHALL publish the web build to the repository's GitHub Pages site, and the README SHALL link to it in its first lines.

#### Scenario: Green main is deployed
- **GIVEN** all CI jobs pass on a push to `main`
- **WHEN** the deploy job runs
- **THEN** the site at the Pages URL serves the new build

### Requirement: Release zips
Pushing a tag starting with `v` SHALL build Linux x64, Windows x64 and macOS universal binaries and publish a GitHub release with one zip per platform holding the binary, `data/`, `LICENSE`, `LICENSE-ASSETS`, `THIRD_PARTY.md` and the README.

#### Scenario: Tag a release
- **WHEN** `v1.0.0` is pushed
- **THEN** the release lists three zips that each run from any folder they are unpacked to
