mod game;

use eframe::egui;
use game::{GameGrid, ROW_COUNT, COLUMN_COUNT, PLAYER_COUNT, COLUMNS_PER_PLAYER};
use serde::{Deserialize, Serialize};
use std::{fs, path::PathBuf};

#[derive(Serialize, Deserialize)]
struct LocalState {
    cells: Vec<Vec<String>>,
    players: [String; PLAYER_COUNT],
}

struct PokerApp {
    grid: GameGrid,
    players: [String; PLAYER_COUNT],
    status: String,
    save_path: PathBuf,
}

impl PokerApp {
    fn new() -> Self {
        let save_path = data_dir().join("poker_autosave.json");
        let mut app = Self {
            grid: GameGrid::default(),
            players: std::array::from_fn(|i| format!("ИГРОК-{}", i + 1)),
            status: String::new(),
            save_path,
        };
        app.load();
        app
    }

    fn load(&mut self) {
        if let Ok(bytes) = fs::read(&self.save_path) {
            if let Ok(state) = serde_json::from_slice::<LocalState>(&bytes) {
                if state.cells.len() == ROW_COUNT
                    && state.cells.iter().all(|row| row.len() == COLUMN_COUNT)
                {
                    self.grid.cells = state.cells;
                    self.players = state.players;
                }
            }
        }
    }

    fn save(&mut self) {
        let state = LocalState {
            cells: self.grid.cells.clone(),
            players: self.players.clone(),
        };
        if let Some(parent) = self.save_path.parent() {
            let _ = fs::create_dir_all(parent);
        }
        self.status = match serde_json::to_vec_pretty(&state)
            .ok()
            .and_then(|bytes| fs::write(&self.save_path, bytes).ok())
        {
            Some(()) => "Сохранено".to_owned(),
            None => "Не удалось сохранить данные".to_owned(),
        };
    }

    fn reset(&mut self) {
        self.grid = GameGrid::default();
        self.players = std::array::from_fn(|i| format!("ИГРОК-{}", i + 1));
        self.save();
    }
}

fn data_dir() -> PathBuf {
    std::env::var_os("APPDATA")
        .map(PathBuf::from)
        .unwrap_or_else(|| std::env::current_dir().unwrap_or_default())
        .join("PokerOfflineRust")
}

impl eframe::App for PokerApp {
    fn update(&mut self, ctx: &egui::Context, _frame: &mut eframe::Frame) {
        egui::TopBottomPanel::top("toolbar").show(ctx, |ui| {
            ui.horizontal(|ui| {
                ui.heading("ПОКЕР ОФЛАЙН");
                ui.separator();
                if ui.button("Сохранить").clicked() { self.save(); }
                if ui.button("Новая игра").clicked() { self.reset(); }
                ui.label(&self.status);
            });
        });

        egui::CentralPanel::default().show(ctx, |ui| {
            ui.horizontal_wrapped(|ui| {
                for p in 0..PLAYER_COUNT {
                    ui.vertical(|ui| {
                        ui.label(format!("Игрок {}", p + 1));
                        ui.add(egui::TextEdit::singleline(&mut self.players[p]).desired_width(125.0));
                    });
                }
            });
            ui.separator();

            let result = self.grid.recalculate();
            egui::ScrollArea::both().auto_shrink([false, false]).show(ui, |ui| {
                egui::Grid::new("poker_table")
                    .striped(true)
                    .spacing([3.0, 3.0])
                    .show(ui, |ui| {
                        ui.label("СТРОКА");
                        for c in 0..COLUMN_COUNT {
                            ui.label(format!("{}·{}", c / COLUMNS_PER_PLAYER + 1, c % COLUMNS_PER_PLAYER + 1));
                        }
                        ui.end_row();

                        for r in 0..ROW_COUNT {
                            ui.label(row_label(r));
                            for c in 0..COLUMN_COUNT {
                                ui.add(
                                    egui::TextEdit::singleline(&mut self.grid.cells[r][c])
                                        .desired_width(42.0)
                                        .horizontal_align(egui::Align::Center),
                                );
                            }
                            ui.end_row();
                        }

                        for (label, value_fn) in [
                            ("ШКОЛА", 0_u8), ("БОНУС", 1), ("ШТРАФ", 2), ("ИТОГ РАУНДА", 3)
                        ] {
                            ui.strong(label);
                            for c in 0..COLUMN_COUNT {
                                let col = &result.columns[c];
                                let value = match value_fn {
                                    0 => if col.has_school_input { col.school.to_string() } else { String::new() },
                                    1 => if col.bonus != 0 { col.bonus.to_string() } else { String::new() },
                                    2 => if col.penalty != 0 { col.penalty.to_string() } else { String::new() },
                                    _ => if col.active { col.round_total.to_string() } else { String::new() },
                                };
                                ui.label(value);
                            }
                            ui.end_row();
                        }

                        ui.strong("ИТОГ ИГРЫ");
                        for p in 0..PLAYER_COUNT {
                            let total = result.player_totals[p];
                            ui.label(format!("{}: {}", self.players[p], total));
                            ui.label("");
                            ui.label("");
                        }
                        ui.end_row();
                    });
            });

            ui.separator();
            ui.horizontal_wrapped(|ui| {
                ui.label(format!("Активных игроков: {}", result.active_players.len()));
                if result.all_finished && !result.active_players.is_empty() {
                    ui.label("Все заполненные партии завершены");
                }
                if let Some(score) = result.qualifying_score {
                    ui.label(format!("Лучший результат выше 200: {score}"));
                }
            });
        });

        ctx.input(|i| {
            if i.key_pressed(egui::Key::S) && i.modifiers.ctrl {
                // Save is also available through the toolbar.
            }
        });
    }
}

fn row_label(row: usize) -> &'static str {
    match row {
        0 => "ТУЗЫ", 1 => "ДВОЙКИ", 2 => "ТРОЙКИ", 3 => "ЧЕТВЁРКИ",
        4 => "ПЯТЁРКИ", 5 => "ШЕСТЁРКИ", 6 => "СЕМЁРКИ", 7 => "ВОСЬМЁРКИ",
        8 => "ДЕВЯТКИ", 9 => "ДЕСЯТКИ", 10 => "ВАЛЕТЫ", 11 => "ДАмы",
        12 => "КОРОЛИ", 13 => "ТУЗЫ (НИЗ)", 14 => "КОМБИНАЦИЯ", _ => "ПОСЛЕДНЯЯ СТРОКА",
    }
}

fn main() -> eframe::Result<()> {
    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title("Покер Офлайн")
            .with_maximized(true)
            .with_min_inner_size([900.0, 600.0]),
        ..Default::default()
    };
    eframe::run_native(
        "Покер Офлайн",
        options,
        Box::new(|_cc| Ok(Box::new(PokerApp::new()))),
    )
}
