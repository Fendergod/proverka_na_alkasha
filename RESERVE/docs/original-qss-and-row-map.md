# Original desktop UI constants recovered from bytecode

Source: original embedded `poker_pc.pyc`, module-level constants and `PokerPCApp._build_ui`.

## Exact row sequence

The original `ROWS_MAP` is exactly:

1. input row 0
2. input row 1
3. input row 2
4. input row 3
5. input row 4
6. input row 5
7. calculated row `SCHOOL`
8. input row 6
9. input row 7
10. input row 8
11. input row 9
12. input row 10
13. input row 11
14. input row 12
15. input row 13
16. input row 14
17. input row 15
18. calculated row `BONUS`
19. calculated row `PENALTY`
20. calculated row `ROUND_TOTAL`
21. calculated row `GAME_TOTAL`

This confirms that the display has 21 visual rows, not 16. The Rust prototype's current table layout does not yet reproduce all original row labels, widgets, or spacing.

## Shared QSS

The original common stylesheet includes:

```css
QMainWindow, QWidget#Root { background-color: #000000; }
QWidget#StageFrame { background-color: #000000; border: 1px solid #FFFFFF; }
QWidget#StageFramePort { background-color: #000000; border: 2px solid #FFFFFF; }
QLabel#RoundHdr { background-color: #5C4B99; color: #FFFFFF; font: bold 24pt "Bookman Old Style"; border: 1px solid #000000; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellPos { background-color: #008040; color: #000000; font: 22pt "Impact"; border: 1px solid #003319; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellNeg { background-color: #D50000; color: #000000; font: 22pt "Impact"; border: 1px solid #7F0000; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellMax { background-color: #1BA37A; color: #FFFFFF; font: 22pt "Impact"; border: 1px solid #004D40; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellSelected { background-color: #FFF59D; color: #000000; font: 22pt "Impact"; border: 3px solid #D50000; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcGameTotal { background-color: #000000; color: #FFEA00; font: 24pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcBonusCell { background-color: #33691E; color: #FFFFFF; font: 20pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcPenalty { background-color: #8B0000; color: #FFFFFF; font: 20pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
```

## Light theme additions

```css
QLabel#CellNormal, QLabel#CellZero { background-color: #ECEFF1; color: #000000; font: 22pt "Impact"; border: 1px solid #37474F; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellPos { background-color: #008040; color: #000000; font: 22pt "Impact"; border: 1px solid #003319; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellNeg { background-color: #D50000; color: #000000; font: 22pt "Impact"; border: 1px solid #7F0000; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellMax { background-color: #1BA37A; color: #FFFFFF; font: 22pt "Impact"; border: 1px solid #004D40; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcSchool, QLabel#CalcBlack { background-color: #000000; color: #FFEA00; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcBonusCell { background-color: #33691E; color: #FFFFFF; font: 20pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcPenalty { background-color: #8B0000; color: #FFFFFF; font: 20pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcGameTotal { background-color: #000000; color: #FFEA00; font: 24pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QWidget#SepCol { background-color: #00838F; }
```

## Dark theme additions

```css
QLabel#CellNormal { background-color: #000000; color: #FFFFFF; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellZero { background-color: transparent; color: #000000; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellPos { background-color: #008040; color: #FFFFFF; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellNeg { background-color: #D50000; color: #000000; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CellMax { background-color: #1BA37A; color: #FFFFFF; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcSchool { background-color: #FFFFFF; color: #000000; font: 22pt "Impact"; border: 1px solid #00838F; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcBlack { background-color: #000000; color: #FFEA00; font: 22pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcBonusCell { background-color: #33691E; color: #FFFFFF; font: 20pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcPenalty { background-color: #8B0000; color: #FFFFFF; font: 20pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QLabel#CalcGameTotal { background-color: #000000; color: #FFEA00; font: 24pt "Impact"; border: 1px solid #FFFFFF; padding: 0px; qproperty-alignment: AlignCenter; }
QWidget#SepCol { background-color: #00838F; }
```

## UI control map

- The three top image controls are `btn_dice1`, `btn_dice2`, and `btn_power`.
- The first invokes `_reset_game`, the second `_toggle_rules`, and the third `_open_exit_menu`.
- Input keypad order is `7 8 9 / 4 5 6 / 1 2 3 / minus 0 backspace`.
- Quick controls include sound, up, theme, left, down, right, and rules.
- The right panel is a `QStackedWidget` with the keypad and rules page.

These are extracted constants and structural facts, not guessed visual replacements. The full pixel layout still requires reconstructing the geometry and widget sizing from the method bodies.
