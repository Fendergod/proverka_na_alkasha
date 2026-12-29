mod game;

use eframe::egui::{self, Color32, RichText, Stroke, Vec2};
use game::{GameGrid, ROW_COUNT, COLUMN_COUNT, PLAYER_COUNT, VALID_VALUES};
use serde::{Deserialize, Serialize};
use std::{fs, path::PathBuf};

#[derive(Serialize, Deserialize, Clone)]
struct LocalState { cells: Vec<Vec<String>>, players: [String; PLAYER_COUNT] }
struct PokerApp {
 grid: GameGrid, players: [String; PLAYER_COUNT], selected: Option<(usize,usize)>, status: String,
 save_path: PathBuf, dark: bool, auto_step: bool, key_sound: bool, show_rules: bool,
 show_settings: bool, show_leaders: bool, undo: Vec<LocalState>, redo: Vec<LocalState>,
}
impl PokerApp {
 fn new()->Self { let save_path=data_dir().join("poker_autosave.json"); let mut a=Self{grid:GameGrid::default(),players:std::array::from_fn(|i|format!("ИГРОК-{}",i+1)),selected:Some((0,0)),status:String::new(),save_path,dark:false,auto_step:false,key_sound:false,show_rules:false,show_settings:false,show_leaders:false,undo:Vec::new(),redo:Vec::new()};a.load();a }
 fn snapshot(&self)->LocalState{LocalState{cells:self.grid.cells.clone(),players:self.players.clone()}}
 fn remember(&mut self){self.undo.push(self.snapshot());if self.undo.len()>100{self.undo.remove(0);}self.redo.clear();}
 fn load(&mut self){if let Ok(b)=fs::read(&self.save_path){if let Ok(s)=serde_json::from_slice::<LocalState>(&b){if s.cells.len()==ROW_COUNT&&s.cells.iter().all(|r|r.len()==COLUMN_COUNT){self.grid.cells=s.cells;self.players=s.players;}}}}
 fn save(&mut self){let s=self.snapshot();if let Some(p)=self.save_path.parent(){let _=fs::create_dir_all(p);}self.status=if serde_json::to_vec_pretty(&s).ok().and_then(|b|fs::write(&self.save_path,b).ok()).is_some(){"СОХРАНЕНО".into()}else{"ОШИБКА СОХРАНЕНИЯ".into()};}
 fn restore(&mut self,s:LocalState){self.grid.cells=s.cells;self.players=s.players;self.save();}
 fn enter(&mut self,ch:&str){let Some((r,c))=self.selected else{return};let old=self.grid.cells[r][c].clone();let next=if ch=="⌫"{if old.is_empty(){return}old[..old.char_indices().last().map(|(i,_)|i).unwrap_or(0)].to_string()}else if ch=="−"{if !VALID_VALUES[r].iter().any(|v|*v<0){return}if old.starts_with('-'){old.trim_start_matches('-').to_string()}else{format!("-{old}")}}else{format!("{old}{ch}")};if next.is_empty()||next=="-"||next.parse::<i32>().ok().is_some_and(|v|VALID_VALUES[r].contains(&v)){if next!=old{self.remember();self.grid.cells[r][c]=next;self.save();if self.auto_step{self.move_cell(1,0);}}}}
 fn move_cell(&mut self,dr:isize,dc:isize){let(r,c)=self.selected.unwrap_or((0,0));self.selected=Some(((r as isize+dr).clamp(0,ROW_COUNT as isize-1)as usize,(c as isize+dc).clamp(0,COLUMN_COUNT as isize-1)as usize));}
 fn undo(&mut self){if let Some(s)=self.undo.pop(){self.redo.push(self.snapshot());self.restore(s);}}
 fn redo(&mut self){if let Some(s)=self.redo.pop(){self.undo.push(self.snapshot());self.restore(s);}}
 fn reset(&mut self){self.remember();self.grid=GameGrid::default();self.players=std::array::from_fn(|i|format!("ИГРОК-{}",i+1));self.save();}
}
fn data_dir()->PathBuf{std::env::var_os("APPDATA").map(PathBuf::from).unwrap_or_else(||std::env::current_dir().unwrap_or_default()).join("PokerOfflineRust")}
const PLAYER_COLORS:[Color32;4]=[Color32::from_rgb(35,90,145),Color32::from_rgb(42,120,82),Color32::from_rgb(150,75,42),Color32::from_rgb(110,75,150)];
fn row_name(r:usize)->String{format!("{}",r+1)}
impl eframe::App for PokerApp {
 fn update(&mut self,ctx:&egui::Context,_frame:&mut eframe::Frame){
  ctx.set_visuals(if self.dark{egui::Visuals::dark()}else{egui::Visuals::light()});
  if ctx.input(|i|i.key_pressed(egui::Key::ArrowUp)){self.move_cell(-1,0)}if ctx.input(|i|i.key_pressed(egui::Key::ArrowDown)){self.move_cell(1,0)}if ctx.input(|i|i.key_pressed(egui::Key::ArrowLeft)){self.move_cell(0,-1)}if ctx.input(|i|i.key_pressed(egui::Key::ArrowRight)){self.move_cell(0,1)}
  for(k,ch)in[(egui::Key::Num0,"0"),(egui::Key::Num1,"1"),(egui::Key::Num2,"2"),(egui::Key::Num3,"3"),(egui::Key::Num4,"4"),(egui::Key::Num5,"5"),(egui::Key::Num6,"6"),(egui::Key::Num7,"7"),(egui::Key::Num8,"8"),(egui::Key::Num9,"9")]{if ctx.input(|i|i.key_pressed(k)){self.enter(ch)}}if ctx.input(|i|i.key_pressed(egui::Key::Backspace)){self.enter("⌫")}if ctx.input(|i|i.key_pressed(egui::Key::Minus)){self.enter("−")}if ctx.input(|i|i.modifiers.ctrl&&i.key_pressed(egui::Key::Z)){self.undo()}if ctx.input(|i|i.modifiers.ctrl&&i.key_pressed(egui::Key::Y)){self.redo()}
  egui::TopBottomPanel::top("toolbar").exact_height(48.0).show(ctx,|ui|{ui.horizontal_centered(|ui|{ui.heading(RichText::new("ПОКЕР ОФЛАЙН").strong().size(22.0));ui.separator();if ui.button("🎲 НОВАЯ ИГРА").clicked(){self.reset()}if ui.button("↶").on_hover_text("Отменить").clicked(){self.undo()}if ui.button("↷").on_hover_text("Повторить").clicked(){self.redo()}if ui.button("💾 СОХРАНИТЬ").clicked(){self.save()}if ui.button("ПРАВИЛА").clicked(){self.show_rules=true}if ui.button("НАСТРОЙКИ").clicked(){self.show_settings=true}if ui.button("РЕКОРДЫ").clicked(){self.show_leaders=true}ui.separator();ui.label(RichText::new(&self.status).color(Color32::LIGHT_GREEN));});});
  egui::CentralPanel::default().show(ctx,|ui|{
   let avail=ui.available_size();let pad_w=(avail.x*0.19).clamp(190.0,300.0);let table_w=(avail.x-pad_w-12.0).max(400.0);
   ui.horizontal(|ui|{
    ui.allocate_ui_with_layout(Vec2::new(table_w,avail.y),egui::Layout::top_down(egui::Align::Min),|ui|{
     ui.horizontal(|ui|{ui.add_sized([table_w*0.10,30.0],egui::Label::new("ИГРОК"));for p in 0..4{let w=(ui.available_width()/((4-p)as f32)).max(80.0);ui.add_sized([w,30.0],egui::TextEdit::singleline(&mut self.players[p]).font(egui::TextStyle::Button));}});
     let label_w=(table_w*0.10).clamp(58.0,105.0);let cell_w=((table_w-label_w)/12.0).max(34.0);let row_h=((avail.y-100.0)/21.0).clamp(25.0,43.0);let result=self.grid.recalculate();let mut edited=false;
     egui::Grid::new("main_score_grid").spacing([1.0,1.0]).show(ui,|ui|{
      ui.add_sized([label_w,row_h],egui::Label::new("РАУНД"));for c in 0..12{let p=c/3;let h=if c%3==0{format!("ИГРОК {}",p+1)}else{format!("{}",c%3+1)};ui.add_sized([cell_w,row_h],egui::Label::new(RichText::new(h).strong().color(PLAYER_COLORS[p])));}ui.end_row();
      for r in 0..16{ui.add_sized([label_w,row_h],egui::Label::new(RichText::new(row_name(r)).strong()));for c in 0..12{let sel=self.selected==Some((r,c));let fill=if sel{Color32::from_rgb(245,190,40)}else{PLAYER_COLORS[c/3].gamma_multiply(0.26)};let response=egui::Frame::new().fill(fill).stroke(Stroke::new(if sel{2.0}else{0.6},if sel{Color32::YELLOW}else{PLAYER_COLORS[c/3]})).inner_margin(2.0).show(ui,|ui|ui.add_sized([cell_w-4.0,row_h-4.0],egui::TextEdit::singleline(&mut self.grid.cells[r][c]).horizontal_align(egui::Align::Center).font(egui::TextStyle::Heading))).inner;if response.changed(){edited=true;}if response.clicked(){self.selected=Some((r,c));}}ui.end_row();}
      for(label,k)in[("ШКОЛА",0u8),("БОНУС",1),("ШТРАФ",2),("ИТОГ РАУНДА",3)]{ui.add_sized([label_w,row_h],egui::Label::new(RichText::new(label).strong()));for c in 0..12{let x=&result.columns[c];let v=match k{0=>if x.has_school_input{x.school.to_string()}else{String::new()},1=>if x.bonus!=0{x.bonus.to_string()}else{String::new()},2=>if x.penalty!=0{x.penalty.to_string()}else{String::new()},_=>if x.active{x.round_total.to_string()}else{String::new()}};let color=match k{1=>Color32::from_rgb(70,170,100),2=>Color32::from_rgb(210,75,65),_=>PLAYER_COLORS[c/3]};ui.add_sized([cell_w,row_h],egui::Label::new(RichText::new(v).strong().color(color)));}ui.end_row();}
      ui.add_sized([label_w,row_h+5.0],egui::Label::new(RichText::new("ИТОГ ИГРЫ").strong().color(Color32::YELLOW)));for p in 0..4{ui.add_sized([cell_w*3.0,row_h+5.0],egui::Label::new(RichText::new(result.player_totals[p].to_string()).strong().size(19.0).color(PLAYER_COLORS[p])));}ui.end_row();
     });if edited{self.save();}
    });
    ui.separator();
    ui.allocate_ui_with_layout(Vec2::new(pad_w,avail.y),egui::Layout::top_down(egui::Align::Center),|ui|{
     ui.heading("ВВОД ЗНАЧЕНИЙ");if let Some((r,c))=self.selected{ui.label(format!("РАУНД {} • ИГРОК {}",r+1,c/3+1));ui.label(format!("Текущее значение: {}",if self.grid.cells[r][c].is_empty(){"—"}else{&self.grid.cells[r][c]}));}
     ui.add_space(8.0);for row in [["7","8","9"],["4","5","6"],["1","2","3"],["−","0","⌫"]]{ui.horizontal(|ui|{for key in row{if ui.add_sized([pad_w/3.2,avail.y*0.075],egui::Button::new(RichText::new(key).size(25.0).strong())).clicked(){self.enter(key)}}});}
     ui.add_space(10.0);ui.checkbox(&mut self.auto_step,"Автопереход");ui.checkbox(&mut self.key_sound,"Звук клавиш");if ui.button("◀ ПРЕДЫДУЩАЯ ЯЧЕЙКА").clicked(){self.move_cell(0,-1)}if ui.button("СЛЕДУЮЩАЯ ЯЧЕЙКА ▶").clicked(){self.move_cell(0,1)}if ui.button("ОЧИСТИТЬ ЯЧЕЙКУ").clicked(){if let Some((r,c))=self.selected{self.remember();self.grid.cells[r][c].clear();self.save();}}
    });
   });
  });
  if self.show_rules{egui::Window::new("ПРАВИЛА ИГРЫ").open(&mut self.show_rules).show(ctx,|ui|{ui.heading("Покер Офлайн");ui.label("Допустимые значения зависят от строки. Итоги, бонусы и штрафы рассчитываются автоматически.");ui.label("Перемещение между ячейками — стрелками клавиатуры.");});}
  if self.show_settings{egui::Window::new("НАСТРОЙКИ").open(&mut self.show_settings).show(ctx,|ui|{ui.checkbox(&mut self.dark,"Тёмная тема");ui.checkbox(&mut self.auto_step,"Автопереход после ввода");ui.checkbox(&mut self.key_sound,"Звук клавиш");});}
  if self.show_leaders{egui::Window::new("РЕКОРДЫ").open(&mut self.show_leaders).show(ctx,|ui|{ui.label("Формат рекордов оригинала ещё не подключён.");});}
 }
}
fn main()->eframe::Result<()>{let options=eframe::NativeOptions{viewport:egui::ViewportBuilder::default().with_title("Покер Офлайн").with_fullscreen(true).with_min_inner_size([1100.0,700.0]),..Default::default()};eframe::run_native("Покер Офлайн",options,Box::new(|_|Ok(Box::new(PokerApp::new()))))}
