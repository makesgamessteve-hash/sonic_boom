# Tasks

## 1. Synthesis
- [x] 1.1 DSP primitives (oscillators, SVF, ADSR, delay, reverb, limiter, drive, crush, FFT); verify `tests/unit/test_dsp.c`
- [x] 1.2 Voices, instruments, effects, samples; verify `tests/unit/test_audio.c` voices and samples cases

## 2. Sequencing
- [x] 2.1 Patterns with quantized swaps, mutes, arrangement; verify `tests/unit/test_audio.c` sequencing cases
- [x] 2.2 Device output, headless lockstep rendering, WAV export; verify the device unit test and `smoke_audio_device`

## 3. Lua music layer
- [x] 3.1 Mini-notation compiler; verify `tests/lua/notation_test.lua`
- [x] 3.2 Song DSL, presets, validation; verify `tests/lua/song_test.lua`
- [x] 3.3 Player, arrangement, song hot reload, Lua API validation; verify `tests/game/audio_test.lua`
- [x] 3.4 Demo song "Ember"; verify it loads in the song test and is audible in the audio game test
