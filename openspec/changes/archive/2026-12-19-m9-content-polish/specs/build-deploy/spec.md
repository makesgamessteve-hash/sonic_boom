## ADDED Requirements

### Requirement: Release zips
Pushing a tag starting with `v` SHALL build Linux x64, Windows x64 and macOS universal binaries and publish a GitHub release with one zip per platform holding the binary, `data/`, `LICENSE`, `LICENSE-ASSETS`, `THIRD_PARTY.md` and the README.

#### Scenario: Tag a release
- **WHEN** `v1.0.0` is pushed
- **THEN** the release lists three zips that each run from any folder they are unpacked to
