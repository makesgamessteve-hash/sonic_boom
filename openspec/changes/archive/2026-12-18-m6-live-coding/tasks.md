# Tasks

## 1. Engine
- [x] 1.1 User folder overlay, `sb.write`/`remove`/`modified`/`list`, `--user`; verify `tests/unit/test_vfs.c`, `test_args.c`
- [x] 1.2 2D overlay and `sb.gfx.rect`/`text`/`screen`; verify `tests/game/live_test.lua` knob case and screenshots
- [x] 1.3 `sb.limit`; verify `tests/unit/test_script.c` instruction_limit and `tests/lua/song_test.lua`

## 2. Live coding
- [x] 2.1 Source edits (knobs, tracks, sections, template); verify `tests/lua/source_test.lua`
- [x] 2.2 Editor, HUD, knob turning with source write-back; verify `tests/game/live_test.lua`
- [x] 2.3 Build palette and song menu (new, copy, load, add section, export, revert); verify `tests/game/live_test.lua`
- [x] 2.4 Error banner and broken-machine marker; verify `tests/game/live_test.lua` broken save case
