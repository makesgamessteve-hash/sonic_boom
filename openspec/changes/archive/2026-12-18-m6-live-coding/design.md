# Design

## The source file is the truth
Every in-game change (knob, new machine, new section) is a text edit of `song.lua`, written to the user folder and hot-reloaded like an external edit. Code and world can never disagree, and a song made in-game is a plain file anyone can read. `knob()` records its line and its position on that line, so a knob turn rewrites exactly that literal.

## User folder overlay
`sb_vfs_path` returns the user copy of a file when one exists, else the data file. Writes and removes only touch the user folder, so "revert" is deleting the user copy. On the web the folder lives in memory until IDBFS arrives in M7.

## Endless loops
Song files run inside `sb.limit(fn, budget)`: a coroutine with a count hook that raises an error after `budget` instructions. It keeps the coverage line hook working by chaining it.

## Overlay
One instanced draw of up to 16384 quads after post-processing, at window resolution so text stays sharp over the low-resolution lens. The font is an 8x8 ASCII bitmap loaded from a text file; non-ASCII characters draw as `?`.

## Shortcuts
- shortcut: the editor moves by byte, so the cursor drifts on lines with non-ASCII characters; upgrade with UTF-8 aware columns if songs need them.
- "Extend land" from the plan is not done: machines can be built anywhere on the existing island.
