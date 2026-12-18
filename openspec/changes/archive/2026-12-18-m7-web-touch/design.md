# Design

## Browser services
`src/core/web.c` exposes `sb.web` with `EM_JS` calls into `Module.sbWeb` (web/pre.js); desktop builds get stubs that report `available = false`. Results that arrive later (an imported song, typed text) wait in JavaScript until the game polls them each frame, so no callbacks run inside Lua.

## Saves
The user folder is an IDBFS mount. `sb_vfs_write` and `sb_vfs_remove` call `sb_web_persist`, which queues one `FS.syncfs` at a time.

## Zip
The writer stores entries uncompressed (songs are small text and samples); the reader handles stored and deflated entries through `DecompressionStream`, so zips made by other tools import too. Entry paths with `..` are refused.

## Touch
Widgets drawn in a frame become the touch targets of the next frame, so layout lives in one place: the code that draws it. Touches never emulate the mouse (`SDL_HINT_TOUCH_MOUSE_EVENTS=0`), so a tap never locks the pointer.

## Phone keyboard
Browsers only open the keyboard from a real tap, so a wanted keyboard focuses a hidden text field on the next `touchend`. A one-space sentinel in the field makes backspace visible as a shorter value.

## Shortcuts
- shortcut: the editor does not scroll sideways, so long lines are cut on narrow phones; add horizontal scrolling if songs need it.
- shortcut: a hardware keyboard on a tablet in touch mode types twice in the editor; check the hidden field's focus if tablets with keyboards matter.
