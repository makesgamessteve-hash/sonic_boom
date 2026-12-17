# asset-layout Specification

## Purpose

Defines where the engine looks for assets and scripts so that content stays outside the executable and can be modified without rebuilding.

## Requirements

### Requirement: Data folder beside the binary
The engine SHALL load all assets and scripts from a `data/` folder next to the executable, and SHALL NOT embed assets in the executable.

#### Scenario: Default data location
- **WHEN** the game starts without a `--data` argument
- **THEN** it reads `data/scripts/main.lua` from the folder containing the executable

#### Scenario: Data folder override
- **WHEN** the game starts with `--data <dir>`
- **THEN** it reads assets and scripts from `<dir>` instead

### Requirement: Safe relative asset paths
Asset paths requested by scripts SHALL be relative to the data folder; paths that are absolute or contain `..` segments MUST be rejected.

#### Scenario: Escaping path rejected
- **WHEN** a script requests `../secret.txt`
- **THEN** the request fails with an error and no file outside the data folder is read

### Requirement: Web assets as loose files
The web build SHALL fetch assets as individual files listed in a generated manifest, so they can be replaced on the web server without rebuilding the WebAssembly binary.

#### Scenario: Manifest lists data files
- **WHEN** the web build is packaged
- **THEN** `data/manifest.json` lists every file under `data/` and the page loads them before the engine starts
