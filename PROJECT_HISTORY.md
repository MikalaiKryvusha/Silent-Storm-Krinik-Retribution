# Krinik-Retribution — Project History (the chronicle)

> The APPEND-ONLY chronicle of how this project lived and grew: closed sessions, shipped phases,
> releases, big decisions in the order they happened. This is where `STATUS.md` sheds its past —
> STATUS stays a short live summary of NOW; everything finished moves HERE (the "bonsai trim" step
> of `/end-chat-soft`).
>
> **Not required reading.** This file is NOT part of `/resume`'s canon set and not in the
> before-every-task minimum — open it only when you actually need the archaeology: how a decision
> came to be, what an old phase contained, when something shipped.
>
> **Chronicle rules (ADR discipline):**
> - **Append-only, newest on top.** A recorded entry is never edited to say something else —
>   history that can be rewritten is not history. Corrections come as NEW entries that reference
>   and supersede the old one.
> - An entry moves here VERBATIM from `STATUS.md` when its work closes — move, don't rewrite;
>   the entry already carries its dates, counters and file pointers.
> - Entries mention versions and dates freely — a chronicle legitimately speaks of old versions,
>   and the update machinery's stale-claims scan knows to leave this file alone.
> - When the file grows unwieldy, split by era: keep the newest era here, move older ones to
>   `PROJECT_HISTORY_<era>.md` files, and leave a one-line index at the top of this file
>   (the pattern large changelogs use).
>
> Living document — never DONE-tagged.

---

## Entries (newest first)

### 2026-12-11 — Архив проверок 10 декабря и публикации карты

Снимки макрокарты и каталога Script опубликованы в обеих частях README на GitHub. Английская часть содержит английские снимки, русская — русские. `npm run map:port` пересобирает HTML и четыре PNG. Проверенные изменения отправляем сразу в `origin/main` по R8.

Владелец опробовал управление камерой в Chromium. СКМ и Ctrl + ПКМ двигают точку обзора, ПКМ поворачивает и наклоняет камеру. [Отчёт](testcases/reports/2026-12-10_camera_controls.md). Весь перенос отслеживается на [интерактивной карте](reports/port-map/index.html). После каждого проверенного игрового шага обновлять соответствующие карточки.

Закрытие 2026-12-10, 22:01 +03:00 по просьбе «закрывай мягко чат». В браузере проверены параметры запуска обеих сторон и отказ при пустой зоне. Нативный эталон за Ось дошёл до диалога с моделями, площадкой и флагами. Браузерная отрисовка персонажей во вступлении и обработка события 1 остаются открытыми.

Проверки закрытия 2026-12-10. Прошли `check:core`, нативные тесты, `build:web`, `doctor`, проверка навыков Kimi и браузерные прогоны базовой сборки, `--intro` и `--entrance`. В живом Win32-сохранении повторно прочитаны карта 3, сложность 1, стартовая зона 123 и вариант 6213. Логи повторных прогонов лежат в `build/close-2026-12-10-*.log`.

Хук учёта прогонов показывает девять унаследованных записей. Эти пути прошли функциональные прогоны `--intro` и `--entrance`, а сохранение и Lua дополнительно проверены отдельными Win32/WASM пробами. [Прогон меню](testcases/reports/2026-12-10_browser_main_menu.md) · [Учёт прогонов](bugs/KAIF/04_test_debt_kind_frozen_at_record_time.md)

### 2026-12-10 — Архив проверок браузерного входа и передачи Codex

KNOWLEDGE: FileIO читает через stdio из виртуальной файловой системы WASM. `lua_dostring` в этой ревизии ставит скрипт в очередь, которую выполняет `lua_executeThreads`. Границы и результаты записаны в [отчёте WASM](testcases/reports/2026-12-06_port_wasm.md) и [карте совместимости](researches/10_port_compatibility.md).

KNOWLEDGE: браузерный раннер ждёт завершения GPU-операции после `main`. Проверка читает пиксели после `MapAsync` и отдельно ловит ошибки устройства вне draw scope. [Контракт NGfx](researches/11_ngfx_quad_contract.md) · [Отчёт](testcases/reports/2026-12-06_ngfx_wasm.md)

KNOWLEDGE: `CopyRegister` выбирает `QRM_NOCOLOR` и сохраняет все четыре канала. Тест использует разные RGBA-квадранты и чтение буфера до композитинга. [Контракт](researches/11_ngfx_quad_contract.md#register-copy-seam) · [Отчёт](testcases/reports/2026-12-06_ngfx_register_copy.md)

KNOWLEDGE: второй проход stencil может скрыть сбой первого. В стенде они читаются по отдельным квадрантам, а отключение записи глубины измеряется поздней проверкой. [Матрица состояний](researches/12_ngfx_render_states.md)

KNOWLEDGE: в Chromium на Windows команда колеса Playwright и полученный страницей DOM deltaY могут
различаться. Проверка сравнивает ядро с доставленным событием. Команда и наблюдения — в
`EXPERIENCE.md` (EXP-0004) и `testcases/reports/2026-12-05_browser_input.md`.

KNOWLEDGE: при дробном DPR эталон буфера вычисляется из фактически измеренного DPR. После CDP detach Chromium может вернуться к плотности рабочего стола, поэтому живой переход проверяется в конце отдельного контекста. [Отчёт](testcases/reports/2026-12-06_browser_capability.md)

KNOWLEDGE: Codex на Windows учитывает регистр буквы диска в одобрении хуков. Замеры и проверка
живого сеанса — в `EXPERIENCE.md` (EXP-0006) и отчёте обновления KAIF 2.10. <!-- KAIF-VERSION-OK: historical update report for the hooks observed on 2026-12-06 -->

Текущая сессия Codex возобновила автономную очередь браузерного порта по плану 28. По указанию владельца для этой сессии действует независимое строгое ревью каждого изменения кода. Владелец уточнил, что окно нативного стенда агент выводит на передний план сам. Голосовой вызов по R6 остаётся для случаев, где действительно нужно участие владельца.

В штатном WASM-входе сборки Entrance работают исходные `NGlobal::LoadConfig` и реестр команд. Chromium подтвердил прямой запуск `mainmenu`, тот же вызов из вложенного `exec` и остановку без `start.cfg`. Дальше нужен обработчик `CICMainMenu` в браузере. [Отчёт WASM](testcases/reports/2026-12-10_browser_startup_config.md)

Передача на границе контекста Codex. Рабочие данные двух вступлений и команды проверки указаны в [отчёте](testcases/reports/2026-12-10_browser_main_menu.md). Хук учёта прогонов всё ещё перечисляет файлы `startup-config`, `scene-script`, `saved-scene` и двух экспортёров. Браузерные функциональные прогоны этих путей выполнены и записаны в отчёте. Изменения `.kaif/kaif.json` и локальные файлы иконок принадлежат рабочему дереву владельца.

Нативный замер движения завершён в 18:16 +03:00. Сохранение перед кликом подтвердило клетку (52, 5) под курсором. После клика Фриц переместился из (53, 5) в (52, 5), AP снизились с 53 до 52. [Прогон](testcases/reports/2026-12-10_native_movement_control.md)

`[OWNER]` · 2026-12-10 20:16 +03:00: «закрывай чат». Первым шагом новой сессии подключить исходный путь `CICBeginGame` к выбранной стороне, сложности и стартовой зоне. Затем обработать поставленное в очередь событие 1 в живой Lua VM и проверить первую следующую команду мира. [План 28](plans/28_epic16_2_browser_entrance.md#player-entry)

Проверки закрытия 10 декабря. Прошли `check:core`, нативные тесты, `build:web`, `doctor`, проверка навыков Kimi и браузерные прогоны базовой сборки, `--intro` и `--entrance`. Проверка вступлений дошла до события интерфейса на обеих картах. [Отчёт](testcases/reports/2026-12-10_browser_main_menu.md)

### 2026-12-10 — Передача после замера движения Win32

**Передача.** `[OWNER]` 2026-12-10 17:42 +03:00: «закрывай чат, в новом продолжим». В новом чате нативный шаг и его цена измерены. Тестовое окно закрыто.

**Проверки закрытия.** 10 декабря прошли нативные тесты, базовая веб-сборка, браузерный прогон и `doctor`.
Локальная сборка Entrance из сохранения `49d0aee…` прошла `--native-hud`, `--squad` и `--cadence`.
Для повторной проверки движения используй эту рабочую папку. Скрипт пробы и сохранения лежат в локальном `build/`.

### 2026-12-10 — Архив прежних статуса и передачи

По уточнению Николая от 6 декабря 2026 года, проект до описанного ниже состояния довела Sol 6.2.

**План 17, 6 декабря.** В Win32 на данных `upstream/Complete` открывается карта по умолчанию. На кадрах видны приседание Фрица и изменение его очков действия (53 → 52 AP). После команды `quit` процесс завершился с кодом 0. [Манифест и повтор](researches/13_native_scene_entry.md#default-mission-on-the-complete-dataset)

KNOWLEDGE: `-loadslot` читает профильный `game.sav`, а снимок `restart.sav` читает отдельный внутриигровой обработчик. [Манифест](researches/13_native_scene_entry.md#local-scene-input-inventory)

Дневной цикл Codex 6 декабря, 10:52–12:00: в 12:00 у Codex кончился недельный лимит, Codex недоступен до 2026-12-12 17:02. До `5e0c296` он закоммитил рельеф Entrance, материалы, отверстия, геометрию, скелет и лицо Фрица. Остальное Claude Code перепроверил и закоммичил 2026-12-06 по направлениям (`849fb2e`…`f246f11`).

**В браузере играется Entrance.** Рельеф, Фриц в очках, оригинальный `OnEnterZone`, 53 AP, приседание стоит одно очко, повтор бесплатный, возврат в стойку восстанавливает меш. Боевая панель по решению D1: имя и AP слева внизу, команды справа внизу. Проверка: `node tools/build.mjs web-terrain <kr_entrance/game.sav>` и `KR_BROWSER_HEADED=1 node tests/browser_mvp.mjs --entrance` → 0; `npm run test:browser` → 0; `npm run lint` → 0. Снимок — `build/entrance-fritz-crouching.png`.

**Чат Claude Code 6 декабря, с 12:04.** Разобрал по журналам Codex, где он работал и что бросил. Записал пять решений владельца, которые Codex услышал в 11:55–11:59, но не записал (`[OWNER]` дословно в коммите `daed126`, по документам — `0e33d64`): направление UI, HD-ассеты как долг, архив растровой графики, шрифты, экономия токенов. Правило R4 и улучшение KAIF [#219](https://github.com/MikalaiKryvusha/KAIF/issues/219) — следствие разбора расхода: четыре потока Codex за час съели ≈ 403 млн токенов. Таблица того, что циклы KAIF приказывают агенту, — [исследование 15](researches/15_autonomous_loops_directives.md). По ней владелец утвердил правки циклов (комментарий к #219) и их унификацию — KAIF [#220](https://github.com/MikalaiKryvusha/KAIF/issues/220). Правило R5: сигналы KAIF отправляются сразу (#221–#223). [Решения D1–D9](researches/14_owner_ui_direction.md)


0. **Правило R4 (`HOUSE_RULES.md`): экономно по токенам, один поток.** Codex запустил работу 10 декабря,
   событие хука `resume` получено. Расход за день: `python -I tools/codex_token_usage.py`.
1. `npm run doctor` · `git status` · `git log --oneline -5`.
2. По [плану 28](plans/28_epic16_2_browser_entrance.md) и таблице «Открытое после Codex»: после первого прохода
   окружения проверить [захват позы](bugs/09_entrance_empty_pose_cache.md), затем подключить отряд Рокко и Клауса и движение. Каждое направление — прогон и отдельный коммит.
3. UI по D1 и D4: панель проверена в браузерных окнах Full HD и 4K. Остались физический экран, портрет и графика кнопок. [Эпик 03](plans/03_EPIC_virtual_ui_pixels.md#направление-ui--решение-владельца) · [Архив графики](plans/29_raster_asset_archive.md)
4. Русская нативная сборка работает с базой GOG (`-GameDb`). Кадр оригинальной боевой панели — эталон для веб-панели (D1).
5. Для проверки оболочки выполнить `npm run build:web` и `$env:KR_BROWSER_HEADED='1'; npm run test:browser`.
   Эталон — C1–C10, K1 при DPR 1, 1,25 и 2, а также две проверки недоступной графики.

Указанный в исторической записи срок недоступности Codex был прогнозом. Работа Codex наблюдалась 10 декабря. Актуальная панель и состав отряда описаны в STATUS.md.


### 2026-12-06 04:04 +03:00 — FileIO, Lua, NGfx и браузерные проверки

`[OWNER]` 2026-12-06 02:04 +03:00 · текущий чат · «в этом чате работай автономно до переполнения контекста».
Автономный пул доведён до проверенного состояния на рубеже 80% окна. Эстафета продолжает работу с входами нативной сцены и выбором раскладки. [Руководство хуков](.kaif/hooks/README.md#codex-installation-and-update)

Исходный `ModulateRegister` дал тот же `[64,90,28,255]`, что авторский эталон: все 64 центральных пикселя при DPR 1 и 2. Отдельно проверены пропуск draw, отсутствующие буфер и регистр, а также ошибка вне области валидации. [Исходный вызов](testcases/reports/2026-12-06_ngfx_wasm.md) · [Эталон](testcases/reports/2026-12-06_ngfx_reference.md)

Исходный `CopyRegister` скопировал авторскую текстуру из регистра 1 в регистр 2. Прямое чтение подтвердило ориентацию четырёх квадрантов и сохранение RGBA, включая ненулевой RGB при альфа 0. [Отчёт](testcases/reports/2026-12-06_ngfx_register_copy.md)

Проверки EmdawnWebGPU прошли 30 из 30 сценариев. `LessEqual` пропускает равную глубину и сохраняет ближний цвет, stencil использует маску и сохраняет значение при успехе и отказе, RGB-маска оставляет альфу назначения. [Отчёт](testcases/reports/2026-12-06_ngfx_render_states.md)

Закрытые пункты автономного пула

- [x] [Фаза 0: закрепить ревизии и контрольные среды](plans/11_DONE_epic10_1_pin_sources.md)
- [x] [Фаза 0: записать контрольные сборки и карту совместимости](plans/20_DONE_epic10_2_compare_controls.md)
- [x] [Фаза 1: staging и первый существующий модуль за PAL](plans/13_DONE_epic12_1_first_pal_module.md)
- [x] [Фаза 2: FileIO и Lua 4.0 в Chromium](plans/21_DONE_epic12_2_wasm_bringup.md)
- [x] [Фаза 3: проследить вызов NGfx и описать контроль геометрии](plans/15_DONE_epic14_1_ngfx_contract.md)
- [x] [Фаза 3: выполнить `NGfx::ModulateRegister` через EmdawnWebGPU](plans/22_DONE_epic14_2_ngfx_modulate_probe.md)
- [x] [Фаза 3: проверить `NGfx::CopyRegister` на авторской текстуре](plans/23_DONE_epic14_3_ngfx_register_copy.md)
- [x] [Фаза 3: проверить первичные режимы глубины, stencil и RGB-маски](plans/24_DONE_epic14_3_ngfx_depth_stencil.md)
- [x] Эпик 03: [инвентаризация координат и сравнение раскладок](plans/04_DONE_epic03_1_coordinate_inventory.md)
- [x] [`.clang-tidy` / `.clang-format` и `npm run lint` для проверяемых адаптеров](plans/25_DONE_cpp_adapter_lint.md)
- [x] [Проверить недоступную графику и дробный DPR на основном стенде](plans/26_DONE_browser_capability_and_fractional_dpr.md)
- [x] [Проверить недоступную графику в отдельной пробе NGfx](plans/27_DONE_webgpu_preflight_for_ngfx_probe.md)

Подтверждённый кодовый коммит `ef0165d`. [Результаты WASM](testcases/reports/2026-12-06_port_wasm.md) · [Виртуальные раскладки](testcases/reports/2026-12-06_virtual_layout_comparison.md) · [Проверка C++](testcases/reports/2026-12-06_cpp_adapter_lint.md) · [Доступность WebGPU](testcases/reports/2026-12-06_webgpu_preflight.md)

### 2026-12-06 — ТЗ переноса, нативная база и первый upstream-код в браузере

Текущий чат работает автономно до штатного порога контекста по распоряжению владельца в 01:07 +03:00.
На пороге завершения выполнить `end-chat-soft` по распоряжению владельца в 01:10 +03:00.
Слова владельца: «работай автономно до переполнения контекста» и «не забудь в конце работы мягко закрыть чат».

По просьбе владельца мастер-план выведен из восьми фаз ТЗ. Записаны пять эпиков переноса и пять
операционных планов ближайших фаз. Зафиксированы upstream-ревизии, нативный контроль Reconstruction,
разница между Android-веткой timskap и локальным портом, а также контрольный `.res`, сделанный штатным
`PkgBuilder`. Кодек из закреплённого Reconstruction дал одинаковый результат Win32 и Chromium.
[Мастер-план](MASTER_PLAN.md) · [База](researches/09_port_input_baseline.md) · [Прогон кодека](testcases/reports/2026-12-06_port_codec.md)

Браузерный прототип сохранён как проверочный стенд ввода и WebGPU. Сетки, движение и маршруты проверены
при DPR 1 и 2. [Доказательства стенда](testcases/reports/2026-12-06_tactical_paths.md)

### 2026-12-06 — KAIF 2.10 и проверки перед продолжением игры

KAIF обновлён до стабильной 2.10. В Codex вход через `$resume`, в Kimi — через `/skill:resume`.
В новом сеансе Codex CLI с путём `d:\work\ai_sandbox\Silent-Storm-Krinik-Retribution` хук отработал,
проверка `--alive` вернула 0. Для того же пути с `D:` Codex показал 18 проектных хуков без одобрения,
хотя хэши регистраций совпали. В текущем чате `--alive` вернул 1.
Проект использует штатные пороги KAIF 2.10. В Codex действуют пять ступеней окна текущего чата.
В Kimi пороги 70%, 75%, 80% и 90% при отключённом автосжатии считаются от полного окна.

Коммиты `cd228fb`, `a9a5667` и `071b6c6`. Перед закрытием прошли проверка границы ядра, нативный набор,
веб-сборка, C1–C6 и K1 в Chromium при DPR 1, проверка 38 навыков Kimi и диагностика инструментов.
[Отчёт миграции](reports/KAIF_UPDATES/KRINIK_RETRIBUTION_KAIF_2.10_UPDATE_REPORT.md).

### Сессия 2 — 2026-11-21 14:39 +03:00: Kimi и первый вертикальный срез ✅
- **37 KAIF-скилов** адаптированы и реально обнаружены Kimi из `.agents/skills/`; вызов `/skill:fable-method`
  подтверждён. Проверка — `npm run kimi:skills`.
- **Kimi CLI 2.7.2** установлен; адаптированные хуки активированы в `~/.kimi-code/config.toml` после
  `kimi doctor`; режим `auto` включён по `[OWNER] «Всегда ДА, разрешаю» · 2026-11-21 · чат этой сессии`.
  В новой сессии наблюдены `UserPromptSubmit` и
  запись usage через `Stop`. Контроль окна — 1 048 576 токенов, пороги 75/80/85/92%.
  После живого compaction хук исправлен: читает `token_counting.measured` на `UserPromptSubmit` и
  `PostToolUse`, а не ждёт `Stop`; 85 %, повтор и re-arm после compaction проверены (`bugs/03_DONE`).
- **Superpowers 7.0.2** имеет нативный Kimi-манифест; установка плагина ещё ждёт действия владельца ниже.
- **Инструменты:** `npm run doctor` — **17/17 OK**. Добавлены vcpkg, Context7 и Serena; Context7 выполнил
  реальный запрос документации, Serena вернула 28 MCP-инструментов.
- **Голос:** `tools/kimi-voice-hook.mjs` зовёт владельца на `PermissionRequest` через существующий
  Silero + Glass (`say.py --file`), фоном и через `pythonw.exe` без окна терминала.
- **Оба native-дерева собраны:** `Silent-Storm-Reconstruction` (Win32 Release) и `silent-storm-port`
  (MSVC x86 Debug, 1356 шагов). Загружены upstream и bgfx; vcpkg-зависимости установлены.
- **Браузерный MVP:** `core/` + native Catch2 + Emscripten/WASM + EmdawnWebGPU + HTML canvas.
  `KR_BROWSER_HEADED=1 npm run test:browser` наблюдал WebGPU ready, mouse, touch и resize 800×600 → 390×844;
  скриншот — `testcases/reports/2026-11-21_browser-mvp.png`.

### Сессия 1 — 2026-11-21: фундамент ✅
- **KAIF 2.9 (+ предрелиз 2.10)** развёрнут из `D:\work\ai_sandbox\KAIF`, язык ru, сфера programming.
- **Название** — Krinik-Retribution (слово владельца); репозиторий GitHub переименован:
  `https://github.com/MikalaiKryvusha/Silent-Storm-Krinik-Retribution`.
- **Карты, мастер-план, домашние правила** заполнены.

### <date> — <session/phase/release title> <✅/🎉>
`<The entry as it lived in STATUS.md — verbatim: what was done, key numbers, file pointers.>`
