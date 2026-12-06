# Krinik-Retribution — текущий статус

> Агент читает этот файл перед каждой задачей и обновляет при каждом значимом изменении. Это главная
> передача эстафеты между сессиями: новая сессия с пустым контекстом должна стать продуктивной по
> одному этому файлу. 🧠 Главный принцип — `PHILOSOPHY.md` (KISS + Оккам); рабочий канон — `AGENT_GUIDE.md`.
>
> ⚠️ **STATUS — сводка «сейчас», не летопись** (ориентир ~200 строк). Закрытое переезжает дословно в
> `PROJECT_HISTORY.md` (стрижка бонсая в `/skill:end-chat-soft`).

---

## Где мы сейчас

`[OWNER]` 2026-12-06 02:04 +03:00 · текущий чат · «в этом чате работай автономно до переполнения контекста».
Автономный пул доведён до проверенного состояния на рубеже 80% окна. Эстафета продолжает работу с входами нативной сцены и выбором раскладки. [Руководство хуков](.kaif/hooks/README.md#codex-installation-and-update)

Владелец задал порядок работы по полному ТЗ переноса существующего кода в браузер. `MASTER_PLAN.md`
повторяет восемь фаз ТЗ, эпики дают переходы, и у каждого эпика есть операционный план ближайшей фазы.
В фазе 0 закрепили исходники и записали карту совместимости. В фазах 1–2 подготовили FileIO и Lua 4.0, сравнили Win32 и Chromium. В фазе 3 исходные `NGfx::ModulateRegister` и `CopyRegister` выполняются через EmdawnWebGPU, первые режимы глубины, stencil и маски записи проверены на авторской геометрии. Для фазы 4 доступен кадровый контроль `INTERMISSION`, а сценарий загрузки сцены открыт. Все пункты текущего автономного пула проверены.
[ТЗ](Krinik_Reforged_TZ_Stack_and_Plan.md) · [Распоряжение](researches/07_owner_port_priority.md)

Zlib 1.1.3 из Reconstruction `37357c5` обработал 20 байт в Win32 и Chromium с CRC32 `5506aeb4`.
Подготовленный FileIO из той же ревизии прочитал 20 байт записи 67 с одинаковым SHA-256 в Win32 и Chromium. Lua 4.0 в обеих средах вернул 42 и 48 на контрольных выражениях и код 3 на ошибочном скрипте.
[Прогон zlib](testcases/reports/2026-12-06_port_codec.md) · [FileIO и Lua](testcases/reports/2026-12-06_port_wasm.md)

Проверка `doctor` теперь держит stdin открытым до ответа MCP-сервера. Все 17 проверок окружения прошли, Serena вернула 28 инструментов. [Отчёт](testcases/reports/2026-12-06_doctor_mcp.md)

`npm run lint` проверяет формат 11 авторских C++-файлов и анализирует шесть единиц трансляции. Отдельные контроли подтвердили ошибку формата и диагностику use-after-move. [Отчёт](testcases/reports/2026-12-06_cpp_adapter_lint.md)

Веб-стенд на `kr_core` проверяет WebGPU, ввод, DPR и тестовую сцену. C1–C10 и K1 прошли при DPR 1, 1,25 и 2. Основная страница различает отсутствие WebGPU API и отсутствие адаптера. [Отчёт](testcases/reports/2026-12-06_browser_capability.md)

Основная страница и проба NGfx используют общую проверку перед запросом адаптера. Проба NGfx прошла 32 сценария, включая два контролируемых отказа запуска. [Отчёт](testcases/reports/2026-12-06_webgpu_preflight.md)
Вызов FileIO и Lua из закреплённой ревизии проверен на отдельных модулях WASM с авторскими входами.
[Прогон стенда](testcases/reports/2026-12-06_tactical_paths.md) · [Исходная база](researches/08_engine_port_phase_baseline.md)

Исходный `ModulateRegister` дал тот же `[64,90,28,255]`, что авторский эталон: все 64 центральных пикселя при DPR 1 и 2. Отдельно проверены пропуск draw, отсутствующие буфер и регистр, а также ошибка вне области валидации. [Исходный вызов](testcases/reports/2026-12-06_ngfx_wasm.md) · [Эталон](testcases/reports/2026-12-06_ngfx_reference.md)

Исходный `CopyRegister` скопировал авторскую текстуру из регистра 1 в регистр 2. Прямое чтение подтвердило ориентацию четырёх квадрантов и сохранение RGBA, включая ненулевой RGB при альфа 0. [Отчёт](testcases/reports/2026-12-06_ngfx_register_copy.md)

Проверки EmdawnWebGPU прошли 30 из 30 сценариев. `LessEqual` пропускает равную глубину и сохраняет ближний цвет, stencil использует маску и сохраняет значение при успехе и отказе, RGB-маска оставляет альфу назначения. [Отчёт](testcases/reports/2026-12-06_ngfx_render_states.md)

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
| 4–5 — Срез и Reconstruction | Загрузчик прослежен. Нужен совместимый вход сцены с камерой, актёром и действием | [17](plans/17_epic16_1_reference_scene.md) · [Манифест](researches/13_native_scene_entry.md) |
| 6–7 — Ресурсы и платформы | После принятого среза | [19](plans/19_epic18_1_resources_baseline.md) |

---

## 🤖 Пул автономных задач (без человека и без особого железа)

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

---

## ❓ Ждёт владельца (интервью / домашние задания)

- 👀 Вычитать опубликованный `README.md` на GitHub; машинная и независимая языковая проверки уже зелёные,
  окончательная оценка текста принадлежит владельцу.
- 🧰 Установить нативный Superpowers в Kimi: `/plugins install D:/work/ai_sandbox/_tools/superpowers`,
  затем `/reload` или `/new`. Проверка — `using-superpowers` появляется в новой сессии.
- 🧰 При запуске новой сессии доверить эту папку Kimi («Trust this folder»), чтобы включить четыре
  проектных MCP-сервера. Без этого Kimi намеренно их не запускает.
- 🧰 Отложенное переименование папки в `Krinik-Retribution`: закрыть VS Code/Kimi, затем в PowerShell
  `Rename-Item D:\work\ai_sandbox\Silent-Storm-Krinik-Retribution Krinik-Retribution`; после — поправить
  пути в `AGENT_GUIDE.md`, обоих MCP-конфигах и хуках Kimi.

---

## Где продолжить в следующей сессии

1. Запустить `$resume` в Codex из `d:\work\ai_sandbox\Silent-Storm-Krinik-Retribution` или
   `/skill:resume` в Kimi Code. Хуки Codex одобрены для пути с `d:`.
2. `npm run doctor` · `git status` · `git log --oneline -5`.
3. Вернуться к [плану 17](plans/17_epic16_1_reference_scene.md) при появлении совместимой нативной сцены. Для следующей фазы UI выбрать раскладку по [измерениям](testcases/reports/2026-12-06_virtual_layout_comparison.md). Сравнение повторяется через `node tools/test-virtual-layout.mjs`.
4. Для проверки оболочки выполнить `npm run build:web` и `$env:KR_BROWSER_HEADED='1'; npm run test:browser`.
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
