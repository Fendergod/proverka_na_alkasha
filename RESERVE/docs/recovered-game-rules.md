# Recovered game rules — original Poker Offline EXE

Source: the exact `poker_pc.pyc` extracted from the user-supplied executable.
The extracted bytecode SHA-256 was independently matched to
`RESERVE/reference/analysis/poker_pc.pyc` before analysis.

Analysis run:
- xdis 6.3.1, CPython bytecode magic 3666 (3.15)
- 202 code objects decoded
- Full disassembly: 1,057,323 bytes
- GitHub Actions run: 52570147950 (successful)

## Confirmed calculation flow (`PokerPCApp._recalculate`, source lines 1646–1711)

- The game has 12 columns, 4 players (3 columns per player), and 16 input rows per column.
- The school value for each column is the sum of its first 6 input rows.
- A school is considered present when at least one of those 6 cells has input.
- Bonus by school sum:
  - >40: +500
  - >35: +300
  - >30: +250
  - >25: +200
  - >20: +150
  - >15: +100
  - >10: +50
  - otherwise: 0
- Penalty by school sum:
  - <= -41: -200
  - <= -31: -150
  - <= -21: -100
  - <= -11: -50
  - otherwise: 0
- Extra school penalty: when the school sum is negative and another player's corresponding column (same column index modulo 3) has a positive school, another 50 points are subtracted.
- Round total = school sum + sum of input rows 6 through 15 + bonus + penalty.
- Player game total = sum of the round totals for that player's three columns.
- A column is active if any of its 16 input cells contains input. A player is active if any of their three columns is active.
- Completion is checked across all 16 rows of every active player's three columns. Empty strings and "-" mean unfinished; values must belong to the corresponding row's `VALID_VALUES` set.
- Leader glow is assigned to active players tied for the highest game total, but only when that highest total is positive.
- When all active players finish, the game checks for totals strictly greater than 200. If any qualify, the highest qualifying score is selected; ties are collected and the first tied player is passed to the finish flow. Otherwise the finish timer is stopped and pending winners are cleared.

## Important implementation boundary

The exact `VALID_VALUES` and `MAX_GAME_VALUES` row mappings, input normalization,
cell navigation, persistence schemas, and all UI geometry still need to be extracted
and verified before implementing the Rust game. Do not substitute guessed rules.
