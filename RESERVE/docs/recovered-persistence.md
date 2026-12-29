# Recovered persistence layout

Source: original executable's decoded bytecode; paths and payload keys are literal.

## Data directory

All four data files are stored under:
`%APPDATA%\PokerDesktop\`
(the code falls back to the expanded user home path if APPDATA is absent).

- `poker_settings.json`
- `poker_autosave.json`
- `poker_saves.json`
- `poker_leaders.json`

## Autosave

The autosave JSON object contains:
- `grid`: the complete grid data (16 rows)
- `players`: the four player-name strings; empty names are replaced by `ИГРОК-1` through `ИГРОК-4`
- `session_id`: current session identifier, or an empty string

Autosave is skipped while loading, in view-only mode, or before player-entry controls exist. Restore requires `grid` to be a list of exactly 16 rows; it deep-copies the grid, restores non-empty player names, restores a non-empty session ID, and refreshes the cells.

## Manual saves

Manual saves are stored in `poker_saves.json` as a JSON value. A saved slot has the keys `name`, `grid`, and `players`. The grid is deep-copied. Player names are stored as the current four entry strings. The save title defaults to the player names joined by hyphens, or `Партия`, followed by the date in `dd.mm.yy` format.

## Leaders

`poker_leaders.json` stores a JSON list. If the file is absent, malformed, or does not contain a list, the reader returns an empty list. Writes use UTF-8 JSON with indentation 2 and non-ASCII characters preserved.

## Undo

Before an edit, the complete `grid_data` is deep-copied onto `undo_stack`; the `redo_stack` is cleared.
