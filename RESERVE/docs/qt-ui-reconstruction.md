# Verified Qt UI reconstruction notes

Source: the disassembly artifact generated from the original EXE's embedded `poker_pc.pyc`.
This file records only facts visible in the bytecode; it is not a visual approximation.

## Framework and root structure

- The original imports Qt Widgets classes including `QApplication`, `QMainWindow`, `QWidget`, `QGridLayout`, `QVBoxLayout`, `QHBoxLayout`, `QStackedWidget`, `QDialog`, `QPushButton`, `QFrame`, and `QGraphicsDropShadowEffect`.
- Drawing and media use `QPainter`, `QPainterPath`, `QPixmap`, `QPen`, `QColor`, `QPolygonF`, `QFont`, and `QFontMetrics`.
- `PokerPCApp._build_ui` (source line 1120) creates a root QWidget named `Root`, sets it as the central widget, and names the main stage `StageFrame` or `StageFramePort` depending on orientation.
- Orientation is read before layout construction. Portrait delegates to a distinct `_build_portrait_ui`; landscape builds a split layout with a left game area and a right stacked control area.
- The landscape left area is a QGridLayout. Its column stretches are calculated for four player groups; a fixed-width separator named `SepCol` is inserted between player groups.
- The main control strip creates three image-backed buttons: `btn_dice1` -> `_reset_game`, `btn_dice2` -> `_toggle_rules`, and `btn_power` -> `_open_exit_menu`.
- The right side uses a QStackedWidget named `right_stack`, with a pad widget and additional control pages.

## Verified table/control elements

- Player name editors are held in `player_entries`.
- Input cells are held in `cell_widgets`; round headers in `round_hdrs`; calculated cells in `calc_widgets`.
- Input cells are custom `CellLabel` widgets, not ordinary text edits.
- The landscape input pad uses custom `VectorKeyBtn` widgets. Its visible key labels include 7, 8, 9 / 4, 5, 6 / 1, 2, 3 / minus, 0, backspace.
- The right-side controls include quick actions for sound and theme, directional navigation (up/left/down/right), and rules.
- Table calculation rows have semantic identifiers: `SCHOOL`, `BONUS`, `PENALTY`, `ROUND_TOTAL`, and `GAME_TOTAL`.
- Dedicated Qt object/style names include `RoundHdr`, `CalcGameTotal`, `CalcSchool`, `CalcBonusCell`, `CalcPenalty`, and `CalcBlack`.

## Original custom widgets/dialogs discovered

- `SplashOverlay`, `StyledDialog`, `ThemeToggleSwitch`
- `LeaderViewOverlay`, `LeaderCongratsDialog`, `LeadersDialog`
- `SettingsDialog`, `ExitMenuDialog`, `SaveNameDialog`, `SlotsDialog`
- `AutoFitLineEdit`, `StretchImage`, `ImgPadBtn`, `VectorKeyBtn`, `CellLabel`
- `PortRoundPngBtn`, `PortRulesOverlay`

## Porting consequence

The previous Rust prototype uses egui, while the original is built from Qt Widgets plus custom-painted Qt controls and QSS styling. An egui redraw cannot be treated as a pixel/behavior-faithful port. The current prototype is therefore not a valid implementation of the requested exact copy. The next implementation stage must reproduce the Qt widget tree, sizing/layout rules, custom painting, and dialogs in Rust using a Qt-backed approach; the original assets and already-recovered game rules must be reused rather than replaced with invented equivalents.

## Remaining unknowns

The disassembly provides method structure and constants, but some visual details depend on runtime geometry, computed values, QSS strings, and image assets. These must be recovered from the corresponding method bodies and bundled resources before claiming a faithful match. This document does not claim that a complete Qt-to-Rust implementation exists.
