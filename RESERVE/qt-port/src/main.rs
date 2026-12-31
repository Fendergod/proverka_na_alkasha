#![windows_subsystem = "windows"]

use std::ffi::{c_char, c_int, CStr};

const ROWS: usize = 16;
const COLS: usize = 12;
const PLAYERS: usize = 4;

const VALID: [&[i32]; ROWS] = [
    &[-3,-2,-1,0,1,2], &[-6,-4,-2,0,2,4], &[-9,-6,-3,0,3,6],
    &[-12,-8,-4,0,4,8], &[-15,-10,-5,0,5,10], &[-18,-12,-6,0,6,12],
    &[0,2,4,6,8,10,12,16,20,24],
    &[0,6,8,10,12,14,16,18,20,22,24,28,32,36,40,44],
    &[0,3,6,9,12,15,18,24,30,36],
    &[0,4,8,12,16,20,24,32,40,48],
    &[0,7,8,9,11,12,13,14,15,16,17,18,19,21,22,23,24,26,27,28,30,32,34,36,38,42,44,46,48,52,54,56],
    &[0,15,30], &[0,20,40],
    &[0,50,60,70,80,90,100,120,140,160,180,200],
    &[0,10,12,14,16,18,20,22,24,26,28,30,32,34,36,38,40,42,44,46,48,50,52,54,56,58,60],
    &[0,4,6,8,10,12,14,16,18,20,22,24,26,28,30,32,34,36,38,40,42,44,46,48,50,52,54,56,58,60,70,80,90,100,120,140,160,180,200],
];

unsafe extern "C" { fn poker_qt_run() -> c_int; }

#[unsafe(no_mangle)]
pub extern "C" fn poker_is_valid(row: c_int, value: c_int) -> bool {
    row >= 0 && (row as usize) < ROWS && VALID[row as usize].contains(&value)
}

#[unsafe(no_mangle)]
pub extern "C" fn poker_row_allows_negative(row: c_int) -> bool {
    row >= 0 && (row as usize) < ROWS && VALID[row as usize].iter().any(|value| *value < 0)
}

#[unsafe(no_mangle)]
pub extern "C" fn poker_is_max_value(row: c_int, value: c_int) -> bool {
    let maximum = match row {
        6 => 24, 7 => 44, 8 => 36, 9 => 48, 10 => 56,
        11 => 30, 12 => 40, 13 => 200, 14 | 15 => 60,
        0 => 2, 1 => 4, 2 => 6, 3 => 8, 4 => 10, 5 => 12,
        _ => return false,
    };
    value == maximum
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn poker_is_valid_prefix(row: c_int, text: *const c_char) -> bool {
    if row < 0 || row as usize >= ROWS || text.is_null() { return false; }
    let Ok(prefix) = (unsafe { CStr::from_ptr(text) }).to_str() else { return false; };
    VALID[row as usize].iter().any(|value| value.to_string().starts_with(prefix))
}

// Output layout: 12 columns × (school, bonus, penalty, round total, active),
// followed by four player totals and all-finished (0/1).
#[unsafe(no_mangle)]
pub unsafe extern "C" fn poker_has_longer_valid_prefix(row: c_int, text: *const c_char) -> bool {
    if row < 0 || row as usize >= ROWS || text.is_null() { return false; }
    let Ok(prefix) = (unsafe { CStr::from_ptr(text) }).to_str() else { return false; };
    VALID[row as usize].iter().any(|value| {
        let candidate = value.to_string();
        candidate.len() > prefix.len() && candidate.starts_with(prefix)
    })
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn poker_recalculate(
    values: *const c_int,
    present: *const u8,
    output: *mut c_int,
) {
    if values.is_null() || present.is_null() || output.is_null() { return; }
    let values = unsafe { std::slice::from_raw_parts(values, ROWS * COLS) };
    let present = unsafe { std::slice::from_raw_parts(present, ROWS * COLS) };
    let out = unsafe { std::slice::from_raw_parts_mut(output, COLS * 5 + PLAYERS + 1) };
    let mut school = [0_i32; COLS];
    let mut active = [false; COLS];
    for c in 0..COLS {
        for r in 0..ROWS {
            let i = r * COLS + c;
            if present[i] != 0 { active[c] = true; }
            if r < 6 { school[c] += values[i]; }
        }
    }
    for c in 0..COLS {
        let s = school[c];
        let bonus = if s > 40 { 500 } else if s > 35 { 300 } else if s > 30 { 250 }
            else if s > 25 { 200 } else if s > 20 { 150 } else if s > 15 { 100 }
            else if s > 10 { 50 } else { 0 };
        let mut penalty = if s <= -41 { -200 } else if s <= -31 { -150 }
            else if s <= -21 { -100 } else if s <= -11 { -50 } else { 0 };
        let ri = c % 3;
        if s < 0 && (0..PLAYERS).any(|p| p * 3 + ri != c && school[p * 3 + ri] > 0) {
            penalty -= 50;
        }
        let lower: i32 = (6..ROWS).map(|r| values[r * COLS + c]).sum();
        let base = c * 5;
        out[base] = s;
        out[base + 1] = bonus;
        out[base + 2] = penalty;
        out[base + 3] = s + lower + bonus + penalty;
        out[base + 4] = if active[c] { 1 } else { 0 };
    }
    for p in 0..PLAYERS {
        out[COLS * 5 + p] = (0..3).map(|r| out[(p * 3 + r) * 5 + 3]).sum();
    }
    let active_players: Vec<usize> = (0..PLAYERS).filter(|p| (0..3).any(|r| active[*p * 3 + r])).collect();
    let finished = !active_players.is_empty() && active_players.iter().all(|p| (0..3).all(|c| (0..ROWS).all(|r| {
        let i = r * COLS + *p * 3 + c;
        present[i] == 1 && VALID[r].contains(&values[i])
    })));
    out[COLS * 5 + PLAYERS] = if finished { 1 } else { 0 };
}

fn main() {
    if std::env::var("POKER_QT_SMOKE_TEST").as_deref() == Ok("1") {
        let path = std::env::var("POKER_QT_SMOKE_OUTPUT")
            .ok()
            .and_then(|p| std::path::PathBuf::from(p).parent().map(|p| p.join("qt-rust-entry.txt")))
            .unwrap_or_else(|| std::path::PathBuf::from("qt-rust-entry.txt"));
        let _ = std::fs::write(path, "rust-main-entered");
    }
    std::process::exit(unsafe { poker_qt_run() });
}

#[cfg(test)]
mod tests {
    use super::*;

    fn calculate(values: &[i32; ROWS * COLS], present: &[u8; ROWS * COLS]) -> [i32; COLS * 5 + PLAYERS + 1] {
        let mut output = [0; COLS * 5 + PLAYERS + 1];
        unsafe { poker_recalculate(values.as_ptr(), present.as_ptr(), output.as_mut_ptr()); }
        output
    }

    #[test]
    fn maximum_values_match_all_original_rows() {
        assert!(poker_is_max_value(13, 200));
        assert!(poker_is_max_value(14, 60));
        assert!(poker_is_max_value(15, 60));
        assert!(!poker_is_max_value(15, 200));
    }

    #[test]
    fn auto_step_prefix_distinguishes_longer_and_complete_values() {
        let longer = std::ffi::CString::new("1").unwrap();
        let complete = std::ffi::CString::new("24").unwrap();
        let single = std::ffi::CString::new("7").unwrap();
        assert!(unsafe { poker_has_longer_valid_prefix(6, longer.as_ptr()) });
        assert!(!unsafe { poker_has_longer_valid_prefix(6, complete.as_ptr()) });
        assert!(!unsafe { poker_has_longer_valid_prefix(10, single.as_ptr()) });
    }

    #[test]
    fn exact_school_bonus_thresholds_and_column_activity() {
        let mut values = [0; ROWS * COLS];
        let mut present = [0; ROWS * COLS];
        for (row, value) in [1, 4, 6, 8, 10, 12].into_iter().enumerate() {
            values[row * COLS] = value;
            present[row * COLS] = 1;
        }
        let output = calculate(&values, &present);
        assert_eq!(output[0], 41);
        assert_eq!(output[1], 500);
        assert_eq!(output[4], 1);
        assert_eq!(output[COLS * 5], 541);
    }

    #[test]
    fn bonus_thresholds_are_strict_and_match_the_original_table() {
        let cases = [
            (10, 0), (11, 50), (15, 50), (16, 100), (20, 100),
            (21, 150), (25, 150), (26, 200), (30, 200), (31, 250),
            (35, 250), (36, 300), (40, 300), (41, 500),
        ];
        for (school, expected_bonus) in cases {
            let mut values = [0; ROWS * COLS];
            let mut present = [0; ROWS * COLS];
            values[0] = school;
            present[0] = 1;
            let output = calculate(&values, &present);
            assert_eq!(output[1], expected_bonus, "school total {school}");
        }
    }

    #[test]
    fn penalty_thresholds_are_inclusive_and_match_the_original_table() {
        let cases = [
            (-10, 0), (-11, -50), (-20, -50), (-21, -100),
            (-30, -100), (-31, -150), (-40, -150), (-41, -200),
        ];
        for (school, expected_penalty) in cases {
            let mut values = [0; ROWS * COLS];
            let mut present = [0; ROWS * COLS];
            values[0] = school;
            present[0] = 1;
            let output = calculate(&values, &present);
            assert_eq!(output[2], expected_penalty, "school total {school}");
        }
    }

    #[test]
    fn negative_school_penalty_includes_cross_player_penalty() {
        let mut values = [0; ROWS * COLS];
        let mut present = [0; ROWS * COLS];
        for (row, value) in [-1, -4, -6, -8, -10, -12].into_iter().enumerate() {
            values[row * COLS] = value;
            present[row * COLS] = 1;
        }
        values[0 * COLS + 3] = 1;
        present[0 * COLS + 3] = 1;
        let output = calculate(&values, &present);
        assert_eq!(output[0], -41);
        assert_eq!(output[2], -250);
    }

    #[test]
    fn final_rows_match_original_allowed_values() {
        // Original VALID_VALUES[13] contains only 0, 50..100 and 120..200.
        assert!(poker_is_valid(13, 0));
        assert!(poker_is_valid(13, 50));
        assert!(poker_is_valid(13, 200));
        for value in [10, 20, 30, 40] { assert!(!poker_is_valid(13, value)); }

        // Original VALID_VALUES[14] is 0 plus the even values from 10 through 60.
        assert!(poker_is_valid(14, 10));
        assert!(poker_is_valid(14, 60));
        assert!(!poker_is_valid(14, 8));
        assert!(!poker_is_valid(14, 70));
        assert!(!poker_is_valid(14, 200));
        // Original VALID_VALUES[15] contains 0, selected small values, and 70..200.
        assert!(poker_is_valid(15, 70));
        assert!(poker_is_valid(15, 200));
        assert_eq!(poker_is_max_value(13, 200), true);
        assert_eq!(poker_is_max_value(14, 60), true);
    }

    #[test]
    fn empty_game_is_not_finished() {
        let values = [0; ROWS * COLS];
        let present = [0; ROWS * COLS];
        let output = calculate(&values, &present);
        assert_eq!(output[COLS * 5 + PLAYERS], 0);
    }

    #[test]
    fn unfinished_dash_is_not_counted_as_a_valid_zero() {
        let values = [0; ROWS * COLS];
        let mut present = [1; ROWS * COLS];
        // One active player's cell contains a dash: present=2 means nonempty but nonnumeric.
        present[7 * COLS + 2] = 2;
        let output = calculate(&values, &present);
        assert_eq!(output[COLS * 5 + PLAYERS], 0);
    }

    #[test]
    fn incomplete_active_player_is_not_finished() {
        let mut values = [0; ROWS * COLS];
        let mut present = [0; ROWS * COLS];
        values[0] = 1;
        present[0] = 1;
        let output = calculate(&values, &present);
        assert_eq!(output[COLS * 5 + PLAYERS], 0);
    }
    #[test]
    fn round_and_game_totals_keep_each_player_round_independent() {
        let mut values = [0; ROWS * COLS];
        let mut present = [0; ROWS * COLS];

        // Player 1: round 1 has two entries; round 2 has one.
        values[0 * COLS + 0] = 1;
        present[0 * COLS + 0] = 1;
        values[7 * COLS + 0] = 6;
        present[7 * COLS + 0] = 1;
        values[0 * COLS + 1] = 2;
        present[0 * COLS + 1] = 1;

        // Player 2: a value in round 1 must not leak into player 1's totals.
        values[0 * COLS + 3] = 1;
        present[0 * COLS + 3] = 1;

        let output = calculate(&values, &present);
        assert_eq!(output[0 * 5 + 3], 7);
        assert_eq!(output[1 * 5 + 3], 2);
        assert_eq!(output[3 * 5 + 3], 1);
        assert_eq!(output[COLS * 5], 9);
        assert_eq!(output[COLS * 5 + 1], 1);
    }

    #[test]
    fn finished_game_ignores_players_with_no_entries_and_checks_final_score() {
        let mut values = [0; ROWS * COLS];
        let mut present = [0; ROWS * COLS];

        // Player 1 has completed all three rounds. Player 2-4 have no entries
        // and therefore must not prevent the game from finishing.
        for row in 0..ROWS {
            for round in 0..3 {
                present[row * COLS + round] = 1;
            }
        }
        values[13 * COLS] = 200;
        values[14 * COLS] = 10;

        let output = calculate(&values, &present);
        assert_eq!(output[COLS * 5 + PLAYERS], 1);
        assert_eq!(output[COLS * 5], 210);
        assert!(output[COLS * 5] > 200);

        // Exactly 200 does not pass the strict leaderboard threshold.
        values[14 * COLS] = 0;
        let exactly_200 = calculate(&values, &present);
        assert_eq!(exactly_200[COLS * 5 + PLAYERS], 1);
        assert_eq!(exactly_200[COLS * 5], 200);
        assert!(!(exactly_200[COLS * 5] > 200));
    }

    #[test]
    fn finished_state_requires_every_cell_of_each_active_player() {
        let mut values = [0; ROWS * COLS];
        let mut present = [0; ROWS * COLS];
        for row in 0..ROWS {
            for round in 0..3 {
                let col = round;
                values[row * COLS + col] = VALID[row][0];
                present[row * COLS + col] = 1;
            }
        }
        let complete = calculate(&values, &present);
        assert_eq!(complete[COLS * 5 + PLAYERS], 1);

        present[15 * COLS + 2] = 0;
        let incomplete = calculate(&values, &present);
        assert_eq!(incomplete[COLS * 5 + PLAYERS], 0);
    }

}
