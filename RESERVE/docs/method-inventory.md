# Инвентаризация методов `poker_pc.pyc`

Источник: строковый дамп извлечённого модуля `reference/analysis/poker_pc_strings.txt`. Это перечень имён и связанных строк, а не восстановленный исходный код. Назначение описано только там, где его подтверждает имя/контекст; алгоритмы не выводятся из названий.

## Жизненный цикл и окно
- `PokerPCApp.__init__`
- `_build_ui`, `_build_portrait_ui`, `_rebuild_for_orientation`, `_fit_aspect_ratio`, `resizeEvent`
- `_show_splash`, `_open_exit_menu`, `closeEvent`
- `_play_fade`, `_step_fade`, `_stop_music`

## Настройки и тема
- `_settings_file`, `_load_settings`, `_save_settings`
- `_get_theme`, `_set_theme`, `_apply_theme`, `_toggle_theme_quick`
- `_get_orientation`, `_set_orientation`
- `_is_auto_step`, `_set_auto_step`
- `_is_key_sound`, `_set_key_sound`, `_toggle_key_sound_quick`, `_play_key_click`
- `_is_muted`, `_set_muted`, `toggle_mute`

В строках явно встречаются ключи `orientation`, `auto_step`, `key_sound` и файл `poker_settings.json`. Полный формат значений пока не подтверждён.

## Ввод и навигация
- `_select_cell`, `_validate_current`, `_input_char`, `_backspace`, `_move`, `keyPressEvent`
- `_get_int`, `_has_any_input`
- `_cycle_street_cell`, `_do_auto_step_down`
- `_on_port_cell_click`, `_cycle_port_round`, `_toggle_port_kbd`, `_toggle_port_kbd_lock`, `_clear_name_focus`

В дампе присутствуют идентификаторы `VALID_VALUES`, `MAX_GAME_VALUES`, `ROWS_MAP` и символьная строка `0123456789-`. Их точные значения/структуры и правила обработки требуют анализа bytecode.

## Игровая таблица и расчёт
- `_apply_cell_style`, `_refresh_all_styles`, `_refresh_cells`, `_save_state`
- `_recalculate`, `_on_party_finished`, `_reset_game`

В контексте `_recalculate` присутствуют имена `school`, `col_actives`, `round_totals`, `game_totals`, `has_school`, `bonus`, `penalty`, `active_players`, `all_finished`, `best_gt`, `is_top`, `above_200`, `best_scorer`, `tied_winners`, `winners`. Это подтверждает наличие соответствующих расчётных стадий/состояний, но не раскрывает формулы.

## Автосохранение и слоты
- `_autosave_file`, `_write_autosave`, `_restore_autosave`
- `_saves_file`, `_get_slots`, `_set_slots`, `_save_to_slot`, `_load_from_slot`, `_delete_slot`

Подтверждённые имена файлов: `poker_autosave.json`, `poker_saves.json`. Встречаются ключи/имена `session_id`, `payload`, `players`, `saved_grid`, `saved_names`, `saved_r`, `saved_c`, `saved_readonly`. Полная схема неизвестна.

## Рекорды и просмотр записи
- `_leaders_file`, `_get_leaders`, `_save_leaders`, `_delete_leader`, `_check_leaderboard`
- `_enter_leader_view`, `_exit_leader_view`
- `LeadersDialog.rebuild_rows`, `LeadersDialog._view_record`, `LeadersDialog._del_leader`
- `LeaderViewOverlay.__init__`, `LeaderViewOverlay.resizeEvent`, `LeaderViewOverlay.close_view`
- `LeaderCongratsDialog.__init__`, `LeaderCongratsDialog._play_fanfare`, `LeaderCongratsDialog.done`

Подтверждено имя `poker_leaders.json`. В контексте проверки рекордов встречаются `score`, `players`, `player_idx`, `real_players`, `snap_players`, `snap_grid`, `target_rec`, `new_rank`, `old_rank`, `top_names`, `tied_winners`. Точные условия допуска, ранжирования и разрешения равенства пока не восстановлены.

## Диалоги и элементы
- `SettingsDialog.__init__`, `_update_pair`, `_on_theme_toggled`, `_on_orient_toggled`, `_on_step_toggled`, `_on_snd_toggled`, `_open_leaders`, `_open_load`
- `SaveNameDialog.__init__`
- `CellLabel.__init__`, `paintEvent`, `mousePressEvent`, `mouseDoubleClickEvent`
- `PortRoundPngBtn.__init__`, `refresh_chip`

## Следующий обязательный шаг
Получить декодирование marshal/code objects и дизассемблирование под magic 227 / CPython 3.15. До этого нельзя надёжно переносить формулы, списки допустимых значений, условия завершения и JSON-схемы.
