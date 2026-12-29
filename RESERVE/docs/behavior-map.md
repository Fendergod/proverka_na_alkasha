# Поведенческая карта оригинала (только подтверждённые следы)

Источник: `reference/Покер Офлайн-original.exe`, извлечённый модуль `reference/analysis/poker_pc.pyc` и строковый дамп `reference/analysis/poker_pc_strings.txt`.

## 1. Точка входа и интерфейс

В строках модуля обнаружены Qt-классы `QApplication`, `QMainWindow`, `QWidget`, `QGridLayout`, `QVBoxLayout`, `QHBoxLayout`, `QStackedWidget`, `QDialog`, `QPushButton`, `QPainter`, `QPixmap`, `QTimer` и другие элементы PyQt6. Главный класс приложения называется `PokerPCApp`.

Найдены методы/обработчики:
- интерфейс: `_build_ui`, `_build_portrait_ui`, `_rebuild_for_orientation`, `_fit_aspect_ratio`, `resizeEvent`;
- ввод: `_select_cell`, `_validate_current`, `_input_char`, `_backspace`, `_move`, `keyPressEvent`;
- представление ячеек: `_apply_cell_style`, `_refresh_all_styles`, `_refresh_cells`, `_cycle_street_cell`;
- расчёт: `_get_int`, `_has_any_input`, `_recalculate`, `_on_party_finished`, `_reset_game`;
- состояние и хранение: `_save_state`, `_write_autosave`, `_restore_autosave`, `_get_slots`, `_set_slots`, `_save_to_slot`, `_load_from_slot`;
- рекорды: `_get_leaders`, `_save_leaders`, `_delete_leader`, `_check_leaderboard`, `_enter_leader_view`, `_exit_leader_view`;
- параметры: `_load_settings`, `_save_settings`, `_get_theme`, `_set_theme`, `_get_orientation`, `_set_orientation`, `_is_auto_step`, `_set_auto_step`, `_is_key_sound`, `_set_key_sound`, `_is_muted`, `_set_muted`.

Это имена методов, полученные из байткодного модуля; сами по себе они не доказывают детали алгоритмов.

## 2. Сохранение и настройки

В модуле явно присутствуют имена файлов:
- `poker_settings.json`;
- `poker_autosave.json`;
- `poker_saves.json`;
- `poker_leaders.json`.

В строках также встречаются ключи/идентификаторы `orientation`, `auto_step`, `key_sound`, `session_id`, `payload`, `players`, `saved_grid`, `saved_names`, `saved_r`, `saved_c`, `saved_readonly`. Полная JSON-схема, обязательность и миграции пока не восстановлены.

## 3. Расчёт и окончание партии

В методе `_recalculate` присутствуют имена локальных переменных/полей:
`school`, `col_actives`, `round_totals`, `game_totals`, `has_school`, `bonus`, `penalty`, `active_players`, `all_finished`, `p_active`, `best_gt`, `is_top`, `above_200`, `best_scorer`, `tied_winners`, `winners`.

Это подтверждает, что исходный код отдельно учитывает школьную часть, бонус, штраф, итоги раунда/игры, активность игроков и состояние завершения. Однако по одному списку имён нельзя достоверно восстановить формулы, критерии участия, допустимые значения или порядок завершения.

Строковый литерал `-10 > 200)` найден рядом с кодом диалога рекордов. Его контекст не позволяет без дизассемблирования утверждать, к какому именно значению и условию он относится. Поэтому порог не переносится в Rust как правило.

## 4. Ввод и валидация

В модуле найдены имена `VALID_VALUES` и `MAX_GAME_VALUES`, а также методы `_validate_current` и `_input_char`. Видно, что ввод фильтруется по допустимым значениям и обрабатывается посимвольно/по строкам. Сами наборы значений в доступном строковом дампе не раскрыты.

## 5. Интерфейсные состояния

В QSS-строках есть отдельные состояния ячеек: `CellNormal`, `CellZero`, `CellPos`, `CellNeg`, `CellMax`, `CellSelected`, а также стили итоговых ячеек `CalcSchool`, `CalcBonusCell`, `CalcPenalty`, `CalcGameTotal`. В модуле присутствуют отдельные сборки альбомной и портретной раскладки.

## 6. Подробный перечень обнаруженных методов

Подробный перечень групп методов, связанных идентификаторов и ограничений см. в [`method-inventory.md`](method-inventory.md). В частности, строковый дамп подтверждает отдельные обработчики для портретной клавиатуры/раскладки, слотов сохранения, таблицы лидеров и диалога поздравления. Это инвентаризация, не доказательство конкретных алгоритмов.

## 7. Ограничение анализа байткода

Файл `poker_pc.pyc` начинается с magic bytes `e3 00 00 00` (десятичное значение 227); рядом в EXE присутствуют `python315.dll` и `sip.cp315-win_amd64.pyd`. Текущая среда анализа использует Python 3.13.5 и не содержит совместимого дизассемблера/декомпилятора Python 3.15. Поэтому полноценное чтение control-flow и констант `co_consts` здесь не выполнено.

Следующий технически корректный шаг — получить дизассемблирование именно для magic 227 / CPython 3.15, а затем восстановить алгоритмы по инструкциям и проверить их на примерах. Никакие игровые правила не следует додумывать по именам переменных.
