# Reverse-engineering inventory

## Source identity

- Input: `Покер Офлайн.exe`
- Size: 68,249,195 bytes
- SHA-256: `5382e1776a10a91f973bd21b990ad997aab9fde125da658f8a39834e8bc1dbdb`
- Format: PE32+ Windows GUI, x86-64
- Extracted application bytecode: `poker_pc.pyc`, 194,611 bytes
- Bundled runtime: Python 3.15 DLL and PyQt6 extension/modules (as identified by bundled filenames)

## Assets

The reference asset folder contains copies of the game-specific icon, image, and audio resources. Qt DLLs, Python runtime DLLs, and generic Qt translations are not copied into the Rust app because they are runtime dependencies of the old executable, not game content.

## Identified UI / behavior surfaces

- Landscape and portrait layouts are both implemented in the original.
- Keyboard and mouse input handlers are present.
- Cell styling distinguishes normal, zero, positive, negative, maximum, and selected states.
- Autosave, named save slots, settings, and leaderboard use JSON files.
- Leaderboard has a full-screen overlay, records dialog, and congratulations dialog.
- Audio resources include intro, exit, fanfare, and short UI sound effects.

## Not yet established

- Exact scoring formula and all allowed values.
- Exact completion/active-player rules.
- Exact JSON schemas and migration behavior.
- Exact visual geometry and responsive calculations.
- Exact leaderboard qualification thresholds and tie behavior.

These must be reconstructed from bytecode and verified; do not infer them from names alone.
