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
