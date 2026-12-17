# Proposal

## Why
The song is the heart of Sonic Boom: the world reacts to it and the player edits it. Before any graphics can represent music, the game must play music that is defined entirely by editable files.

## What Changes
- A synthesizer in C: band-limited oscillators, noise, state-variable filter, envelopes, pitch envelope, LFO, glide, sample playback, drive, bit crushing, ping-pong delay, shared reverb, master limiter.
- A sequencer in C: looping patterns per track, changes quantized to the next bar, a song arrangement of sections that decides which tracks play, sample-accurate timing.
- Music analysis for visuals: per-track loudness, master loudness and peak, 8-band spectrum, and a log of played notes.
- Offline rendering to WAV and lockstep rendering in headless mode, so tests are deterministic.
- A Lua mini-notation for patterns, a song file format (Lua with a sandboxed set of building functions), instrument presets, and a player that applies songs and reloads them when the file changes.
- A first demo song, "Ember".

## Capabilities

### New Capabilities
- `audio-engine`: synthesis, sequencing, arrangement, analysis, and export.
- `song-format`: how songs, instruments, tracks, and patterns are written.

### Modified Capabilities
None.

## Impact
New `src/audio/`, `data/scripts/music/`, `data/songs/ember/`, `data/assets/sounds/rim.wav`. Adds `--audio` command-line option.
