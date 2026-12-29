# Recovered input and validation behavior

Source: original `poker_pc.pyc`, decoded with xdis 6.3.1.
Methods examined: `_get_int` (1637), `_validate_current` (1494),
`_input_char` (1515), `_recalculate` (1646).

## Confirmed behavior

- Input is accepted only when the selected row/column indices are valid; if there is no selection, typing selects cell (row 0, column 0).
- Read of a cell as an integer returns 0 when its text cannot be converted to an integer.
- Empty cell text passes current-cell validation. Non-empty text must parse as an integer and belong to `VALID_VALUES[selected_row]`.
- Invalid current-cell content is cleared, its widget is cleared, all cell styles are refreshed, and totals are recalculated.
- Typing is ignored in view-only mode.
- A typed hyphen is accepted only if the selected row's valid-value set contains -1. It toggles between "-" and empty text.
- Digit input is appended to the current text, except:
  - if current text is "0" or "-0", the new digit replaces it;
  - if current text is "-", typing 0 produces "0";
  - otherwise the digit is appended.
- The resulting candidate is accepted only if its integer value is in the selected row's `VALID_VALUES` set. Invalid candidates are ignored.
- An unchanged candidate is ignored.
- Before a change, the current game state is saved; then the cell model and widget are updated, styles refreshed, and totals recalculated.
- The maximum-value hit sound is selected when the new integer equals `MAX_GAME_VALUES.get(row, (row + 1) * 2)`.
- Auto-step uses a timer and the existing auto-step setting; the source method calls the delayed step handler after a valid input.

## Still to extract

The exact row-by-row `VALID_VALUES` mapping and `MAX_GAME_VALUES` dictionary must be recovered from module initialization before implementing the Rust validator. The bytecode analysis is now available as a GitHub Actions artifact; no guessed row values should be substituted.
