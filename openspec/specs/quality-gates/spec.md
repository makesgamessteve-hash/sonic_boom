# quality-gates Specification

## Purpose

Defines the automated checks every change must pass so that the codebase stays tested and specified as it grows.

## Requirements

### Requirement: C line coverage gate
C engine sources SHALL reach at least 95% line coverage across unit and game tests on the Linux build; CI MUST fail below that.

#### Scenario: Coverage below threshold fails CI
- **WHEN** C line coverage measured by CI is below 95%
- **THEN** the CI job fails

### Requirement: Lua line coverage gate
Lua scripts under `data/scripts/` SHALL reach at least 95% line coverage when the Lua and game tests run; CI MUST fail below that.

#### Scenario: Lua coverage is measured by the engine
- **WHEN** the engine runs with `--lua-coverage <file>`
- **THEN** it writes the executed lines of every loaded script to `<file>` in lcov format

### Requirement: Specs stay valid
OpenSpec artifacts SHALL pass `openspec validate --all --strict` in CI.

#### Scenario: Invalid spec fails CI
- **WHEN** a spec file is malformed
- **THEN** the CI job fails
