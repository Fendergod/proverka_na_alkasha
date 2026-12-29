# Additional exact landscape geometry from original bytecode

Recovered from `PokerPCApp._build_ui` (original source line 1120):

- The stage layout is a `QHBoxLayout` with margins 1 px on all sides and spacing 4 px.
- The left score area is a `QGridLayout` with zero margins and zero spacing.
- Grid column 0 stretch = 22.
- Each of the four player groups contains three score columns, each with stretch = 6.
- Between player groups, the original inserts a `QWidget` named `SepCol`, fixed width = 5 px, spanning grid rows 0 through 22.
- Grid row 0 stretch = 12.
- Grid row 1 stretch = 10.
- Grid rows 2 through 22 each have stretch = 10.
- The left-side background asset is a `StretchImage("left_full")` placed at grid row 0, column 0, spanning 23 rows and one column.
- The top controls live in a transparent QWidget with a QHBoxLayout, margins (4, 10, 4, 4), spacing 6.
- Three image controls are created in sequence: `btn_dice1`, `btn_dice2`, `btn_power`; each is added with stretch 1 and transparent/no-border styling.

The 23 grid rows are consistent with the 21 entries in `ROWS_MAP` plus the two additional control/header rows. This is a structural reconstruction, not a guessed percentage-based layout.
