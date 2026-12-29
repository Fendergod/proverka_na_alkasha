# Exact row value tables recovered from the original EXE

Source: module initialization bytecode in the verified original `poker_pc.pyc`.
These are the literal `VALID_VALUES` entries, indexed by input row 0–15.

| Row | Allowed integer values |
|---:|---|
| 0 | -3, -2, -1, 0, 1, 2 |
| 1 | -6, -4, -2, 0, 2, 4 |
| 2 | -9, -6, -3, 0, 3, 6 |
| 3 | -12, -8, -4, 0, 4, 8 |
| 4 | -15, -10, -5, 0, 5, 10 |
| 5 | -18, -12, -6, 0, 6, 12 |
| 6 | 0, 2, 4, 6, 8, 10, 12, 16, 20, 24 |
| 7 | 0, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 28, 32, 36, 40, 44 |
| 8 | 0, 3, 6, 9, 12, 15, 18, 24, 30, 36 |
| 9 | 0, 4, 8, 12, 16, 20, 24, 32, 40, 48 |
| 10 | 0, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 24, 26, 27, 28, 30, 32, 34, 36, 38, 42, 44, 46, 48, 52, 54, 56 |
| 11 | 0, 15, 30 |
| 12 | 0, 20, 40 |
| 13 | 0, 50, 60, 70, 80, 90, 100, 120, 140, 160, 180, 200 |
| 14 | 0, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60 |
| 15 | 0, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 70, 80, 90, 100, 120, 140, 160, 180, 200 |

## Exact maximum-hit values

The literal `MAX_GAME_VALUES` dictionary is:

| Row | Maximum |
|---:|---:|
| 6 | 24 |
| 7 | 44 |
| 8 | 36 |
| 9 | 48 |
| 10 | 56 |
| 11 | 30 |
| 12 | 40 |
| 13 | 200 |
| 14 | 60 |
| 15 | 60 |

For rows absent from that dictionary, the input handler uses the fallback
`(row + 1) * 2`. This table is recovered from module initialization bytecode,
not inferred from UI labels.
