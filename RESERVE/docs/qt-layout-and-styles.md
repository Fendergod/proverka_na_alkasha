# Verified original interface details — bytecode extraction

This document supplements `qt-ui-reconstruction.md`. It records recovered constants and control structure from the original embedded module. It is not a claim that the Rust port is complete.

## Landscape layout

- Root central widget object name: `Root`.
- Main stage object name: `StageFrame`; portrait stage: `StageFramePort`.
- Landscape stage uses a `QHBoxLayout` with margins `(1, 1, 1, 1)` and spacing `4`.
- Left game area is a `QGridLayout` with margins `(0, 0, 0, 0)` and spacing `0`.
- Grid column 0 stretch is `22`.
- Four player column groups are constructed in a loop; a separator widget named `SepCol` is inserted between player groups.
- Top image controls use object names `btn_dice1`, `btn_dice2`, `btn_power`; callbacks are reset game, toggle rules, and open exit menu.
- Cell rows are constructed from `ROWS_MAP`; input widgets are custom `CellLabel` objects and calculation rows are QLabel objects with dedicated object names.
- `GAME_TOTAL` spans three columns for each player.

## Portrait layout

- Uses a separate `QVBoxLayout` and its own `QGridLayout`; it is not a rotated landscape screen.
- Has a separate `port_kbd` widget and dedicated `PortRoundPngBtn` controls.
- Creates top-left and top-right control groups, including distinct rules/reset/exit buttons.
- Uses separate portrait labels for round and game-total display.
- Portrait-specific image/button widgets include `ImgPadBtn` and `PortRoundPngBtn`.

## Cell state styling

The original applies one of these object/style states to cell widgets:
- `CellNormal`
- `CellMax`
- `CellPos`
- `CellNeg`
- `CellZero`
- `CellSelected`

The selection state is applied in addition to the value-dependent state. The original also distinguishes portrait round cells and view-only cells. A Rust implementation must preserve these separate visual states rather than flattening every cell into one generic text field.

## Exact theme-dependent label styles

The bytecode contains these exact styles for the portrait round and game-total labels:

Dark:
`background:#000000; color:#FFEA00; font: bold 16pt "Bookman Old Style"; border:1px solid #FFFFFF;`

Dark game total:
`background:#000000; color:#FFEA00; font: bold 21pt "Bookman Old Style"; border:1px solid #FFFFFF;`

Light:
`background:#FFFFFF; color:#000000; font: bold 16pt "Bookman Old Style"; border:1px solid #37474F;`

Light game total:
`background:#FFFFFF; color:#000000; font: bold 21pt "Bookman Old Style"; border:1px solid #37474F;`

The complete global QSS constants are separately stored as `DARK_CSS` and `LIGHT_CSS` in the bytecode module and must be extracted in full before visual parity can be claimed.

## Settings behavior confirmed from method constants

- Settings are loaded from a UTF-8 JSON file; non-dictionary content is not treated as a valid settings dictionary.
- Confirmed default values include `muted = false`, `theme = "light"`, and `orientation = "landscape"`.
- Theme values used by the quick toggle are `"dark"` and `"light"`.
- The settings writer serializes JSON with `ensure_ascii=False` and indentation `2`.
- The settings methods separately manage mute, theme, orientation, auto-step, and key-sound state. Exact full key/value schema still needs extraction.

## Fidelity requirements for the Rust implementation

The current egui prototype does not implement the original Qt object tree, Qt sizing policies, QSS state system, custom-painted controls, image button behavior, or separate portrait layout. It must not be used as evidence of a faithful UI port. The next implementation should use a Qt-backed Rust layer and map the original widgets and styles directly, then validate screenshots at matching window sizes and orientations.
