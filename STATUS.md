# Krinik-Retribution — текущий статус

> Агент читает этот файл перед каждой задачей и обновляет при каждом значимом изменении. Это главная
> передача эстафеты между сессиями: новая сессия с пустым контекстом должна стать продуктивной по
> одному этому файлу. 🧠 Главный принцип — `PHILOSOPHY.md` (KISS + Оккам); рабочий канон — `AGENT_GUIDE.md`.
>
> ⚠️ **STATUS — сводка «сейчас», не летопись** (ориентир ~200 строк). Закрытое переезжает дословно в
> `PROJECT_HISTORY.md` (стрижка бонсая в `/skill:end-chat-soft`).

---

## Результат, который нужен владельцу

Николаю нужна **играбельная портированная в браузер версия игры**. Работа продолжается до этого результата.

`[OWNER]` · чат 2026-12-06, 10:30 +03:00

> Что Заказчику, Владельцу - Николаю - нужна играбельная портированная в браузер версия игры.
>
> и пока это не сделано - РАБОТАЕМ, ДЕЛАЕМ!

## Где мы сейчас

По уточнению Николая от 6 декабря 2026 года, проект до описанного ниже состояния довела Sol 6.2.

**План 17, 6 декабря.** В Win32 на данных `upstream/Complete` открывается карта по умолчанию. На кадрах видны приседание Фрица и изменение его очков действия (53 → 52 AP). После команды `quit` процесс завершился с кодом 0. [Манифест и повтор](researches/13_native_scene_entry.md#default-mission-on-the-complete-dataset)

KNOWLEDGE: `-loadslot` читает профильный `game.sav`, а снимок `restart.sav` читает отдельный внутриигровой обработчик. [Манифест](researches/13_native_scene_entry.md#local-scene-input-inventory)

Дневной цикл Codex 6 декабря, 10:52–12:00, закоммичен до `5e0c296`: рельеф Entrance из сохранения на WebGPU, материалы рельефа, отверстия по сохранённым контурам, геометрия, скелет и лицо Фрица. Остальное лежит в рабочем дереве незакоммиченным — карта ниже, в разделе «Работа Codex на полпути». В 12:00 у Codex кончился недельный лимит; Codex недоступен до 2026-12-12 17:02. [Отверстия](testcases/reports/2026-12-06_terrain_holes.md) · [Поза Фрица](testcases/reports/2026-12-06_actor_pose.md)

**Чат Claude Code 6 декабря, с 12:04.** Разобрал по журналам Codex, где он работал и что бросил. Записал пять решений владельца, которые Codex услышал в 11:55–11:59, но не записал (дословно — `daed126`, по документам — `0e33d64`): направление UI, HD-ассеты как долг, архив растровой графики, шрифты, экономия токенов. Правило R4 и улучшение KAIF [#219](https://github.com/MikalaiKryvusha/KAIF/issues/219) — следствие разбора расхода: четыре потока Codex за час съели ≈ 403 млн токенов. Таблица того, что циклы KAIF приказывают агенту, — [исследование 15](researches/15_autonomous_loops_directives.md). По ней владелец утвердил правки циклов (комментарий к #219) и их унификацию — KAIF [#220](https://github.com/MikalaiKryvusha/KAIF/issues/220). [Решения D1–D5](researches/14_owner_ui_direction.md)

## Работа Codex на полпути — не закоммичена, проверена частично

Снимок рабочего дерева на прогон закрытия 2026-12-06 12:19 +03:00. Хук тестового долга числит 12 файлов, правленных после последнего прогона (`node .kaif/hooks/test-after-code.mjs --status`). Закрытие 12:19 собрало веб-цель из этого дерева: `check:core`, `test:native`, `build:web`, `doctor` — зелёные; `test:browser` красный из-за двух 404 на `entrance-hud.css` (заготовка панели ниже). С закоммиченным `web/index.html` C1–C10, K1 и DPR проходят. [Отчёт закрытия](testcases/reports/2026-12-06_closing_rebuild.md)

| Направление | Файлы | Что заявил Codex (по его журналам и отчётам; мной не перепроверено, кроме selftest хука) | Что осталось |
|---|---|---|---|
| Сцена Entrance в браузере | `platform/web/{terrain_view,actor_view,terrain_asset,main}.*`, `platform/web/CMakeLists.txt`, `tools/{build,prepare-web-scene,scene-data}.mjs`, `tests/browser_mvp.mjs`, `package.json` | В 11:49 Codex показал превью: Фриц на рельефе, `OnEnterZone` выполняется, 53 → 52 AP при приседании | После правок не прогонялось: `node tools/build.mjs web-entrance`, `$env:KR_BROWSER_HEADED='1'; node tests/browser_mvp.mjs --entrance`, затем коммит |
| Сохранённая сцена | `port/saved-scene/*`, `tools/{stage,test}-saved-scene.mjs` | — | `node tools/test-saved-scene.mjs <Entrance game.sav>` |
| Скрипт Entrance | `port/scene-script/*`, `tools/{export-scene-script.py,stage-scene-script.mjs,test-scene-script.mjs}`, `port/lua-probe/CMakeLists.txt` | 7 сценариев в Win32 и Chromium ([отчёт](testcases/reports/2026-12-06_entrance_script.md)) | Повтор `node tools/test-scene-script.mjs --native-save <путь>`, коммит |
| Проекция камеры | `port/scene-camera-projection/*`, `tools/{export-native-projection.py,stage-native-projection.mjs,test-native-projection.mjs}` | Win32 и Chromium ([отчёт](testcases/reports/2026-12-06_native_projection.md)) | Повтор `node tools/test-native-projection.mjs`, коммит |
| Стойка и AP | `port/stance/*`, `tools/{native_stance.py,stage-stance.mjs,test-stance.mjs}` | [Отчёт](testcases/reports/2026-12-06_native_stance_ap.md) | `stance.h/.cpp` правились после отчёта — повтор `node tools/test-stance.mjs`, коммит |
| Общая запись геометрии | `port/geometry-record/`, `port/actor-geometry/actor-geometry.cpp`, `tools/{export-native-actor.py,stage-actor-geometry.mjs}` | — | Вынос общего кода в 11:52; повторить проверку геометрии Фрица |
| Голова Фрица | `port/native-head/bake.cpp`, `tools/{bake-native-head,native-head-host}.mjs` | Коммит `5e0c296` | Правки после коммита не проверены |
| Движение | `tools/export-native-movement.py` | Win32: четыре направления на клетку, расход AP, отказ на занятой клетке | Экспорт навигации отклоняет эталонное сохранение; в браузере движения нет |
| Отряд: Рокко и Клаус | `port/scene-squad/*`, `tools/{export-native-squad.py,prepare-native-squad.mjs}` | Экспорт моделей, материалов и поз | Код отображения частичный; CMake, WASM и проверка картинки не сделаны |
| Окружение: деревья, кусты, камни | `port/static-geometry/*`, `tools/{export-native-props.py,package-static-geometry.py,test-static-geometry.mjs}` | Нативно 224 экземпляра; загрузчик прошёл Win32 и Chromium | Отрисовка в WebGPU и отчёт |
| Боевая панель UI | `web/index.html`, `web/entrance-hud.css` | — | Заготовка 12:00: имя, AP, режим хода, стойка, камера, «Large controls». `tools/build.mjs` не копирует CSS; к WASM не подключена |
| Хук тестового долга | `.kaif/hooks/test-after-code.mjs`, `.kaif/kaif.json` | `--selftest`: all ok (12:07) | Ручная правка машинерии KAIF: оформить тикет в `bugs/KAIF/` или откатить |
| Нативный стенд | `tools/native-reference-scene.ps1`, `tools/native_save.py` | — | `powershell -NoProfile -File tools/native-reference-scene.ps1 -Scene Entrance` |

Владелец задал порядок работы по полному ТЗ переноса существующего кода в браузер. `MASTER_PLAN.md`
повторяет восемь фаз ТЗ, эпики дают переходы, и у каждого эпика есть операционный план ближайшей фазы.
В фазе 0 закрепили исходники и записали карту совместимости. В фазах 1–2 подготовили FileIO и Lua 4.0, сравнили Win32 и Chromium. В фазе 3 исходные `NGfx::ModulateRegister` и `CopyRegister` выполняются через EmdawnWebGPU, первые режимы глубины, stencil и маски записи проверены на авторской геометрии. В фазе 4 на Windows получены кадры до и после приседания в миссии `map -1`. Все пункты текущего автономного пула проверены.
[ТЗ](Krinik_Reforged_TZ_Stack_and_Plan.md) · [Распоряжение](researches/07_owner_port_priority.md)

Zlib 1.1.3 из Reconstruction `37357c5` обработал 20 байт в Win32 и Chromium с CRC32 `5506aeb4`.
Подготовленный FileIO из той же ревизии прочитал 20 байт записи 67 с одинаковым SHA-256 в Win32 и Chromium. Lua 4.0 в обеих средах вернул 42 и 48 на контрольных выражениях и код 3 на ошибочном скрипте.
[Прогон zlib](testcases/reports/2026-12-06_port_codec.md) · [FileIO и Lua](testcases/reports/2026-12-06_port_wasm.md)

Проверка `doctor` теперь держит stdin открытым до ответа MCP-сервера. Все 17 проверок окружения прошли, Serena вернула 28 инструментов. [Отчёт](testcases/reports/2026-12-06_doctor_mcp.md)

`npm run lint` проверяет формат 11 авторских C++-файлов и анализирует шесть единиц трансляции. [Текущий состав](testcases/reports/2026-12-06_webgpu_preflight.md) · [Контроль формата и use-after-move](testcases/reports/2026-12-06_cpp_adapter_lint.md)

Веб-стенд на `kr_core` проверяет WebGPU, ввод, DPR и тестовую сцену. C1–C10 и K1 прошли при DPR 1, 1,25 и 2. Основная страница различает отсутствие WebGPU API и отсутствие адаптера. [Отчёт](testcases/reports/2026-12-06_browser_capability.md)

Основная страница и проба NGfx используют общую проверку перед запросом адаптера. Проба NGfx прошла 32 сценария, включая два контролируемых отказа запуска. [Отчёт](testcases/reports/2026-12-06_webgpu_preflight.md)
[Исходная база](researches/08_engine_port_phase_baseline.md)

Прогоны NGfx по модуляции цвета, копированию регистра, глубине, stencil и маске записи собраны в [истории проекта](PROJECT_HISTORY.md).

Reconstruction `37357c5` собран в Win32. С подготовленными шрифтами и текстурами отрисовал `INTERMISSION`
и завершился по `quit`. Обычное меню с доступными данными падает. Нативно прогнали отдельно установленную
версию «Часовых — Redesigned». [Отчёт запуска](testcases/reports/2026-12-06_native_source_baseline.md)

Krinik собирает собственную оболочку и адаптеры вокруг выбранных технических частей движка. Заимствования
закрепляем ревизиями и проверками. Виртуальные координаты остаются сквозной задачей. [Правило R3](HOUSE_RULES.md#r3-выбирай-отдельные-технические-решения-для-нашего-проекта) · [Эпик 03](plans/03_EPIC_virtual_ui_pixels.md)

Сравнение раскладок подтвердило независимость CSS-геометрии от DPR и разрешения буфера. В портрете фиксированный вариант сжал кнопку до 19,5 CSS px, адаптивный сохранил 48 CSS px. Chromium перенаправил касания сразу за краем кнопки на неё. Эти наблюдения остаются входом для выбора раскладки и обработки нажатий. [Сравнение](testcases/reports/2026-12-06_virtual_layout_comparison.md)

| Фаза ТЗ | Состояние | План |
|---|---|---|
| 0 — Контрольная база | Ревизии и карта закреплены | [20](plans/20_DONE_epic10_2_compare_controls.md) |
| 1–2 — PAL и WASM | Проверены FileIO и Lua | [13](plans/13_DONE_epic12_1_first_pal_module.md) · [21](plans/21_DONE_epic12_2_wasm_bringup.md) |
| 3 — NGfx-WebGPU | Первый набор вызовов и состояний проверен | [22](plans/22_DONE_epic14_2_ngfx_modulate_probe.md) · [23](plans/23_DONE_epic14_3_ngfx_register_copy.md) · [24](plans/24_DONE_epic14_3_ngfx_depth_stencil.md) |
| 4–5 — Срез и Reconstruction | Entrance проверена в Win32. Chromium читает сетку высот из её сохранения | [17](plans/17_DONE_epic16_1_reference_scene.md) · [Манифест](researches/13_native_scene_entry.md) |
| 6–7 — Ресурсы и платформы | После принятого среза | [19](plans/19_epic18_1_resources_baseline.md) |

---

## 🤖 Пул автономных задач (без человека и без особого железа)

Доступный пул этой сессии завершён. [Закрытые пункты](PROJECT_HISTORY.md)

---

## ❓ Ждёт владельца (интервью / домашние задания)

- 👀 Вычитать `README.md`: 2026-12-06 12:22 +03:00 обновлён абзац «Текущее состояние» в обоих языках (Entrance в
  Win32, рельеф в Chromium, Фриц). Машинная проверка голоса — 0 находок; независимая проверка §7B не
  делалась (R4: субагент с полной преамбулой канона ради двух абзацев).
- 📨 Отчёт об обновлении KAIF 2.10 `reports/KAIF_UPDATES/KRINIK_RETRIBUTION_KAIF_2.10_UPDATE_REPORT.md`
  не доставлен: сессия 5 декабря пометила «publication awaits authorization». Отправить —
  `node .kaif/kaif-core.mjs report reports/KAIF_UPDATES/KRINIK_RETRIBUTION_KAIF_2.10_UPDATE_REPORT.md`?
- 🧰 Установить нативный Superpowers в Kimi: `/plugins install D:/work/ai_sandbox/_tools/superpowers`,
  затем `/reload` или `/new`. Проверка — `using-superpowers` появляется в новой сессии.
- 🧰 При запуске новой сессии доверить эту папку Kimi («Trust this folder»), чтобы включить четыре
  проектных MCP-сервера. Без этого Kimi намеренно их не запускает.
- 🧰 Отложенное переименование папки в `Krinik-Retribution`: закрыть VS Code/Kimi, затем в PowerShell
  `Rename-Item D:\work\ai_sandbox\Silent-Storm-Krinik-Retribution Krinik-Retribution`; после — поправить
  пути в `AGENT_GUIDE.md`, обоих MCP-конфигах и хуках Kimi.

---

## Где продолжить в следующей сессии

0. **Правило R4 (`HOUSE_RULES.md`): экономно по токенам, один поток.** Codex недоступен до 2026-12-12 17:02 —
   входить через `resume` в Claude Code или `/skill:resume` в Kimi Code. Расход Codex за день:
   `python -I tools/codex_token_usage.py`.
1. `npm run doctor` · `git status` · `git log --oneline -5`.
2. Довести до коммитов работу Codex по таблице «Работа Codex на полпути». Сначала проверенные направления: скрипт
   Entrance, проекция камеры, стойка и AP — повторить их команды, коммит на каждое отдельно. Потом сцена
   Entrance в браузере и сохранённая сцена. Хук тестового долга — тикет в `bugs/KAIF/` или откат.
3. По [плану 28](plans/28_epic16_2_browser_entrance.md): отрисовка окружения, отряд Рокко и Клауса, движение.
4. UI по решению владельца D1 «хорошо, тогда делаем, как ты написал» (дословно в коммите `daed126`; [эпик 03](plans/03_EPIC_virtual_ui_pixels.md#направление-ui--решение-владельца)): подключить
   заготовку нижней боевой панели Entrance (в том числе копирование `entrance-hud.css` в `tools/build.mjs`), проверить
   при 1920×1080 и 3840×2160. Архив растровой графики — [план 29](plans/29_raster_asset_archive.md).
5. Для проверки оболочки выполнить `npm run build:web` и `$env:KR_BROWSER_HEADED='1'; npm run test:browser`.
   Эталон — C1–C10, K1 при DPR 1, 1,25 и 2, а также две проверки недоступной графики.

Черновик `plans/silent-storm-wasm-port-plan.md` находится в локальной рабочей папке. Рабочий план переноса — восемь фаз `MASTER_PLAN.md` и связанные эпики по ТЗ.

KNOWLEDGE: FileIO читает через stdio из виртуальной файловой системы WASM. `lua_dostring` в этой ревизии ставит скрипт в очередь, которую выполняет `lua_executeThreads`. Границы и результаты записаны в [отчёте WASM](testcases/reports/2026-12-06_port_wasm.md) и [карте совместимости](researches/10_port_compatibility.md).

KNOWLEDGE: браузерный раннер ждёт завершения GPU-операции после `main`. Проверка читает пиксели после `MapAsync` и отдельно ловит ошибки устройства вне draw scope. [Контракт NGfx](researches/11_ngfx_quad_contract.md) · [Отчёт](testcases/reports/2026-12-06_ngfx_wasm.md)

KNOWLEDGE: `CopyRegister` выбирает `QRM_NOCOLOR` и сохраняет все четыре канала. Тест использует разные RGBA-квадранты и чтение буфера до композитинга. [Контракт](researches/11_ngfx_quad_contract.md#register-copy-seam) · [Отчёт](testcases/reports/2026-12-06_ngfx_register_copy.md)

KNOWLEDGE: второй проход stencil может скрыть сбой первого. В стенде они читаются по отдельным квадрантам, а отключение записи глубины измеряется поздней проверкой. [Матрица состояний](researches/12_ngfx_render_states.md)

KNOWLEDGE: в Chromium на Windows команда колеса Playwright и полученный страницей DOM deltaY могут
различаться. Проверка сравнивает ядро с доставленным событием. Команда и наблюдения — в
`EXPERIENCE.md` (EXP-0004) и `testcases/reports/2026-12-05_browser_input.md`.

KNOWLEDGE: при дробном DPR эталон буфера вычисляется из фактически измеренного DPR. После CDP detach Chromium может вернуться к плотности рабочего стола, поэтому живой переход проверяется в конце отдельного контекста. [Отчёт](testcases/reports/2026-12-06_browser_capability.md)

KNOWLEDGE: Codex на Windows учитывает регистр буквы диска в одобрении хуков. Замеры и проверка
живого сеанса — в `EXPERIENCE.md` (EXP-0006) и отчёте обновления KAIF 2.10.

KNOWLEDGE: локальная папка `silent-storm-port/` ведёт к TanghaohanSC. Отдельная ветка `android-port`
из проекта timskap содержит перечень адаптаций под NDK и ARM64 для будущего исследования WASM-порта.
В Reconstruction есть два новых коммита и два уже доступных локально изменения для эпика UI.
[Сверка источников](researches/01_source_and_toolchain_recon.md#upstream-review-2026-12-06)

Локальная Reconstruction обновлена до `37357c5`. Для WASM отмечены первые места с x86-ассемблером
и платформенными заголовками в `Main` и `Misc`. [Инвентаризация](researches/01_source_and_toolchain_recon.md#browser-port-inventory-from-the-android-staging-rules)

---

## Открытые баги

- `bugs/01_reconstruction_native_runtime.md` — сборка есть, runtime на текущих данных не принят.
- `bugs/02_port_native_runtime.md` — сборка есть, `silent_storm.exe` завершается без принятого окна.
  Эти исследования не блокируют уже проверенный новый WebGPU-срез.

KNOWLEDGE: расход агента растёт как «потоки × запросы × контекст на запрос»; модель и усилие на него почти не влияют (Sol xhigh ≈ 90–95 млн/ч, Astra medium ≈ 97 млн/ч в одном потоке). Записано в `EXPERIENCE.md` EXP-0022 и `HOUSE_RULES.md` R4. Журналы Codex `~/.codex/sessions/ГГГГ/ММ/ДД/*.jsonl` хранят сообщения владельца дословно — по ним восстанавливаются незаписанные решения.
