# Tasks

## 1. Input
- [x] 1.1 `src/input/input.c`: keyboard, mouse, gamepad, touch state and event forwarding; verify with `tests/game/input_test.lua`
- [x] 1.2 Test hooks `sb.input.inject` and `sb.input.test_pad`; verify the input test drives all event types
- [x] 1.3 `scripts/game/input.lua` action mapping; verify diagonal normalization and gamepad look in the input test

## 2. Scripting
- [x] 2.1 Sandbox and data-folder `require`; verify in `tests/unit/test_script.c` and boot test
- [x] 2.2 `scripts/lib/hot.lua`; verify reload, failed reload, and interval in `tests/lua/hot_test.lua`
