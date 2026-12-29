//! Pure game rules recovered from the original Poker Offline executable.

pub const ROW_COUNT: usize = 16;
pub const COLUMN_COUNT: usize = 12;
pub const PLAYER_COUNT: usize = 4;
pub const COLUMNS_PER_PLAYER: usize = 3;

pub const VALID_VALUES: [&[i32]; ROW_COUNT] = [
    &[-3, -2, -1, 0, 1, 2],
    &[-6, -4, -2, 0, 2, 4],
    &[-9, -6, -3, 0, 3, 6],
    &[-12, -8, -4, 0, 4, 8],
    &[-15, -10, -5, 0, 5, 10],
    &[-18, -12, -6, 0, 6, 12],
    &[0, 2, 4, 6, 8, 10, 12, 16, 20, 24],
    &[0, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 28, 32, 36, 40, 44],
    &[0, 3, 6, 9, 12, 15, 18, 24, 30, 36],
    &[0, 4, 8, 12, 16, 20, 24, 32, 40, 48],
    &[0, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 24, 26, 27, 28, 30, 32, 34, 36, 38, 42, 44, 46, 48, 52, 54, 56],
    &[0, 15, 30],
    &[0, 20, 40],
    &[0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 120, 140, 160, 180, 200],
    &[0, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60],
    &[0, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 70, 80, 90, 100, 120, 140, 160, 180, 200],
];

pub fn max_game_value(row: usize) -> i32 {
    match row {
        6 => 24, 7 => 44, 8 => 36, 9 => 48, 10 => 56,
        11 => 30, 12 => 40, 13 => 200, 14 | 15 => 60,
        _ => ((row + 1) * 2) as i32,
    }
}

pub fn is_valid_value(row: usize, value: i32) -> bool {
    VALID_VALUES.get(row).is_some_and(|values| values.contains(&value))
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct GameGrid {
    /// Rows first, then columns: exactly 16 × 12 strings.
    pub cells: Vec<Vec<String>>,
}

impl Default for GameGrid {
    fn default() -> Self {
        Self { cells: vec![vec![String::new(); COLUMN_COUNT]; ROW_COUNT] }
    }
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ColumnScore {
    pub school: i32,
    pub has_school_input: bool,
    pub bonus: i32,
    pub penalty: i32,
    pub round_total: i32,
    pub active: bool,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Recalculation {
    pub columns: Vec<ColumnScore>,
    pub player_totals: [i32; PLAYER_COUNT],
    pub active_players: Vec<usize>,
    pub all_finished: bool,
    pub top_players: Vec<usize>,
    pub qualifying_winners: Vec<usize>,
    pub qualifying_score: Option<i32>,
}

impl GameGrid {
    pub fn set(&mut self, row: usize, column: usize, value: impl Into<String>) -> bool {
        if row >= ROW_COUNT || column >= COLUMN_COUNT { return false; }
        self.cells[row][column] = value.into();
        true
    }

    pub fn recalculate(&self) -> Recalculation {
        let mut columns = Vec::with_capacity(COLUMN_COUNT);
        let mut schools = [0_i32; COLUMN_COUNT];
        let mut school_present = [false; COLUMN_COUNT];
        let mut active = [false; COLUMN_COUNT];

        for c in 0..COLUMN_COUNT {
            for r in 0..6 {
                let value = self.integer_at(r, c);
                schools[c] += value;
                if !self.cells[r][c].trim().is_empty() {
                    school_present[c] = true;
                }
            }
            active[c] = (0..ROW_COUNT).any(|r| !self.cells[r][c].trim().is_empty());
        }

        for c in 0..COLUMN_COUNT {
            let school = schools[c];
            let bonus = if school > 40 { 500 }
                else if school > 35 { 300 }
                else if school > 30 { 250 }
                else if school > 25 { 200 }
                else if school > 20 { 150 }
                else if school > 15 { 100 }
                else if school > 10 { 50 }
                else { 0 };
            let mut penalty = if school <= -41 { -200 }
                else if school <= -31 { -150 }
                else if school <= -21 { -100 }
                else if school <= -11 { -50 }
                else { 0 };
            let round_index = c % COLUMNS_PER_PLAYER;
            if school < 0 && (0..PLAYER_COUNT).any(|p| {
                let other = p * COLUMNS_PER_PLAYER + round_index;
                other != c && schools[other] > 0
            }) {
                penalty -= 50;
            }
            let lower_rows: i32 = (6..ROW_COUNT).map(|r| self.integer_at(r, c)).sum();
            columns.push(ColumnScore {
                school,
                has_school_input: school_present[c],
                bonus,
                penalty,
                round_total: school + lower_rows + bonus + penalty,
                active: active[c],
            });
        }

        let mut player_totals = [0_i32; PLAYER_COUNT];
        let mut active_players = Vec::new();
        for p in 0..PLAYER_COUNT {
            let cols = p * COLUMNS_PER_PLAYER..(p + 1) * COLUMNS_PER_PLAYER;
            player_totals[p] = cols.clone().map(|c| columns[c].round_total).sum();
            if cols.clone().any(|c| columns[c].active) {
                active_players.push(p);
            }
        }

        let all_finished = active_players.iter().all(|&p| {
            (p * COLUMNS_PER_PLAYER..(p + 1) * COLUMNS_PER_PLAYER).all(|c| {
                (0..ROW_COUNT).all(|r| {
                    let text = self.cells[r][c].trim();
                    if text.is_empty() || text == "-" { return false; }
                    text.parse::<i32>().ok().is_some_and(|v| is_valid_value(r, v))
                })
            })
        });

        let best_total = active_players.iter().map(|&p| player_totals[p]).max();
        let top_players = best_total.filter(|&score| score > 0).map_or_else(Vec::new, |best| {
            active_players.iter().copied().filter(|&p| player_totals[p] == best).collect()
        });

        let eligible: Vec<(usize, i32)> = active_players.iter().copied()
            .filter_map(|p| (player_totals[p] > 200).then_some((p, player_totals[p])))
            .collect();
        let qualifying_score = eligible.iter().map(|(_, score)| *score).max();
        let qualifying_winners = qualifying_score.map_or_else(Vec::new, |best| {
            eligible.iter().filter_map(|(p, score)| (*score == best).then_some(*p)).collect()
        });

        Recalculation { columns, player_totals, active_players, all_finished, top_players, qualifying_winners, qualifying_score }
    }

    fn integer_at(&self, row: usize, column: usize) -> i32 {
        self.cells.get(row).and_then(|r| r.get(column))
            .and_then(|s| s.trim().parse::<i32>().ok()).unwrap_or(0)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn exact_row_validation_and_maximums() {
        assert!(is_valid_value(0, -3));
        assert!(!is_valid_value(0, 3));
        assert!(is_valid_value(10, 56));
        assert!(is_valid_value(13, 10));
        assert!(is_valid_value(13, 40));
        assert!(!is_valid_value(10, 55));
        assert!(!is_valid_value(13, 110));
        assert_eq!(max_game_value(13), 200);
        assert_eq!(max_game_value(5), 12);
    }

    #[test]
    fn school_bonus_and_round_total() {
        let mut game = GameGrid::default();
        for (row, value) in [2, 4, 6, 8, 10, 6].into_iter().enumerate() {
            game.set(row, 0, value.to_string());
        }
        game.set(6, 0, "24");
        let result = game.recalculate();
        assert_eq!(result.columns[0].school, 36);
        assert_eq!(result.columns[0].bonus, 300);
        assert_eq!(result.columns[0].round_total, 360);
    }

    #[test]
    fn negative_school_gets_cross_player_penalty_when_peer_school_is_positive() {
        let mut game = GameGrid::default();
        game.set(0, 0, "-3");
        game.set(0, 3, "1");
        let result = game.recalculate();
        assert_eq!(result.columns[0].penalty, -50);
    }
}
