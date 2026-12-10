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

KAIF 2.11-rc1 установлен из локального пакета 10 декабря 2026 года. `update-verify` прошёл, результат записан в `.kaif/last-update.json`. [Полевой отчёт](reports/KAIF_UPDATES/KRINIK_RETRIBUTION_KAIF_2.11-rc1_UPDATE_REPORT.md).
Владелец настроил дочерние потоки Codex. Проектный `.codex/config.toml` повторяет пользовательские значения: Sol 6.2, усилие high, один дочерний поток на сессию.

По уточнению Николая от 6 декабря 2026 года, проект до описанного ниже состояния довела Sol 6.2.

**План 17, 6 декабря.** В Win32 на данных `upstream/Complete` открывается карта по умолчанию. На кадрах видны приседание Фрица и изменение его очков действия (53 → 52 AP). После команды `quit` процесс завершился с кодом 0. [Манифест и повтор](researches/13_native_scene_entry.md#default-mission-on-the-complete-dataset)

KNOWLEDGE: `-loadslot` читает профильный `game.sav`, а снимок `restart.sav` читает отдельный внутриигровой обработчик. [Манифест](researches/13_native_scene_entry.md#local-scene-input-inventory)

Дневной цикл Codex 6 декабря, 10:52–12:00: в 12:00 у Codex кончился недельный лимит, Codex недоступен до 2026-12-12 17:02. До `5e0c296` он закоммитил рельеф Entrance, материалы, отверстия, геометрию, скелет и лицо Фрица. Остальное Claude Code перепроверил и закоммичил 2026-12-06 по направлениям (`849fb2e`…`f246f11`).

**В браузере играется Entrance.** Рельеф, Фриц в очках, оригинальный `OnEnterZone`, 53 AP, приседание стоит одно очко, повтор бесплатный, возврат в стойку восстанавливает меш. Боевая панель по решению D1: имя и AP слева внизу, команды справа внизу. Проверка: `node tools/build.mjs web-terrain <kr_entrance/game.sav>` и `KR_BROWSER_HEADED=1 node tests/browser_mvp.mjs --entrance` → 0; `npm run test:browser` → 0; `npm run lint` → 0. Снимок — `build/entrance-fritz-crouching.png`.

**Чат Claude Code 6 декабря, с 12:04.** Разобрал по журналам Codex, где он работал и что бросил. Записал пять решений владельца, которые Codex услышал в 11:55–11:59, но не записал (`[OWNER]` дословно в коммите `daed126`, по документам — `0e33d64`): направление UI, HD-ассеты как долг, архив растровой графики, шрифты, экономия токенов. Правило R4 и улучшение KAIF [#219](https://github.com/MikalaiKryvusha/KAIF/issues/219) — следствие разбора расхода: четыре потока Codex за час съели ≈ 403 млн токенов. Таблица того, что циклы KAIF приказывают агенту, — [исследование 15](researches/15_autonomous_loops_directives.md). По ней владелец утвердил правки циклов (комментарий к #219) и их унификацию — KAIF [#220](https://github.com/MikalaiKryvusha/KAIF/issues/220). Правило R5: сигналы KAIF отправляются сразу (#221–#223). [Решения D1–D9](researches/14_owner_ui_direction.md)

**Архив растровой графики готов (план 29).** `assets-local/raster/png/` — 15 342 PNG верхнего мип-уровня (вне git), `ui-textures.csv` — 611 текстур интерфейса с названиями из `UITextures`. Владелец может апскейлить (идея 02). [Отчёт](testcases/reports/2026-12-06_raster_archive.md) · README модов переведены на русский рядом с оригиналами (`tools/translate-mod-readmes.py`).

**Апскейл (D10, [план 30](plans/30_upscale_pipeline.md)).** Владелец: «будем делать апскейл, будешь приносить мне на отсмотр и согласование, какие текстуры какой моделью лучше получаются» (2026-12-06 13:20); агент прогоняет модели и приносит слепые сравнения на утверждение. Поставлены chaiNNer 0.26.1, модели PyTorch (UltraSharpV2, Real-ESRGAN x4plus и аниме, Nomos8kSC, LSDIRplus) и NCNN-модели из KARTUN; Upscayl 2.15 уже был. Карты рельефа, блеска и маски через фото-модели не гоняем — роли текстур читаются из `game.db`. Следующий шаг — роли, наборы образцов, первый лист сравнения.

## Открытое после Codex — закоммичено, но не доделано

| Направление | Что есть | Что осталось |
|---|---|---|
| Окружение: деревья, кусты, камни | Загрузчик `port/static-geometry`, `node tools/test-static-geometry.mjs` → 0 | Отрисовка в WebGPU; по словам Codex, нативно 224 экземпляра (мной не перепроверено) |
| Отряд: Рокко и Клаус | Тип `SquadActor` подключён к веб-цели; экспортёры `tools/export-native-squad.py`, `prepare-native-squad.mjs` — wip | Отрисовка; в `port/scene-squad/CMakeLists.txt` указан `probe.cpp`, которого нет, — отдельная проба отряда не соберётся |
| Движение | `tools/export-native-movement.py` — wip | По словам Codex, экспорт навигации отклоняет эталонное сохранение; движения в браузере нет |
| Боевая панель | Подключена и со стилями | Проверка при 1920×1080 и 3840×2160 (D1); русские надписи; масштабируемый шрифт (D4) |
| Ярлыки на рабочем столе | Три `.lnk`, см. `HOUSE_RULES.md` §6 | Нативная сборка — только `-nosound`, на английской базе |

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
- 🔁 Предложения агента по циклам в KAIF [#220](https://github.com/MikalaiKryvusha/KAIF/issues/220): пункты 3 и 4
  владелец утвердил. Пункт 1 («кусок — коммит») уже есть в каноне циклов, нарушение закрывает пункт 4.
  Пункт 2 («строка передачи после задачи») тоже есть в каноне; новое в нём только слежение за остатком
  лимита — ждёт решения владельца.
- 🧰 Установить нативный Superpowers в Kimi: `/plugins install D:/work/ai_sandbox/_tools/superpowers`,
  затем `/reload` или `/new`. Проверка — `using-superpowers` появляется в новой сессии.
- 🧰 При запуске новой сессии доверить эту папку Kimi («Trust this folder»), чтобы включить четыре
  проектных MCP-сервера. Без этого Kimi намеренно их не запускает.
- 🧰 Отложенное переименование папки в `Krinik-Retribution`: закрыть VS Code/Kimi, затем в PowerShell
  `Rename-Item D:\work\ai_sandbox\Silent-Storm-Krinik-Retribution Krinik-Retribution`; после — поправить
  пути в `AGENT_GUIDE.md`, обоих MCP-конфигах и хуках Kimi.

---

## Где продолжить в следующей сессии

**Долги владельца на новый чат** (`[OWNER]` 2026-12-06 13:26 +03:00: «долги на новый чат: — подключить голосовой движок; — собрать MVP конвеер апскейла, принести Николаю на отсмотр увеличенную текстуру какой-нибудь травы, или дерева, или лица, чтобы николай посмотрел, как разные модели справляются»):

- [ ] **Голосовой движок.** `node .kaif/tools/contour/voice-soft.mjs --file <файл> --play` сейчас отвечает «no engine rendered the phrase (neither KAIF_VOICE_RENDER nor KAIF_VOICE_BASE_TOOL is set)». Движок есть: Silero + Glass, `D:\work\ai_sandbox\tools\silero_tts\venv\Scripts\pythonw.exe -I D:\work\ai_sandbox\tools\silero_tts\say.py --file <фраза.txt>` (`HOUSE_RULES.md` §6). Подключить его к KAIF и проверить: фраза прозвучала.
- [ ] **MVP конвейера апскейла** ([план 30](plans/30_upscale_pipeline.md)). Взять одну текстуру травы, дерева или лица из `assets-local/raster/png/Textures/` (например, портрет 5890 «Abala» — лицо, 195×233), увеличить ×4 несколькими моделями (Upscayl: ultrasharp-4x, ultramix-balanced-4x, digital-art-4x, remacri-4x; KARTUN NCNN: NMKD-Siax; PyTorch: UltraSharpV2), собрать одну HTML-страницу сравнения со слепыми метками и ключом отдельно и открыть её владельцу. Движок: `C:\Program Files\Upscayl\resources\bin\upscayl-bin.exe -i <in> -o <out> -s 4 -m <папка моделей> -n <модель> -f png`.

0. **Правило R4 (`HOUSE_RULES.md`): экономно по токенам, один поток.** Codex недоступен до 2026-12-12 17:02 —
   входить через `resume` в Claude Code или `/skill:resume` в Kimi Code. Расход Codex за день:
   `python -I tools/codex_token_usage.py`.
1. `npm run doctor` · `git status` · `git log --oneline -5`.
2. По [плану 28](plans/28_epic16_2_browser_entrance.md) и таблице «Открытое после Codex»: отрисовка окружения в
   WebGPU, отряд Рокко и Клауса, движение. Каждое направление — прогон и отдельный коммит.
3. UI по решению владельца D1 «хорошо, тогда делаем, как ты написал» (дословно в коммите `daed126`;
   [эпик 03](plans/03_EPIC_virtual_ui_pixels.md#направление-ui--решение-владельца)): боевая панель подключена,
   проверить её при 1920×1080 и 3840×2160, перевести надписи на русский, шрифт по D4. Архив растровой
   графики — [план 29](plans/29_raster_asset_archive.md).
4. Русская нативная сборка работает с базой GOG (`-GameDb`). Кадр оригинальной боевой панели — эталон для веб-панели (D1).
5. Для проверки оболочки выполнить `npm run build:web` и `$env:KR_BROWSER_HEADED='1'; npm run test:browser`.
   Эталон — C1–C10, K1 при DPR 1, 1,25 и 2, а также две проверки недоступной графики.

Черновик `plans/silent-storm-wasm-port-plan.md` находится в локальной рабочей папке и исключён из git через `.git/info/exclude`. Рабочий план переноса — восемь фаз `MASTER_PLAN.md` и связанные эпики по ТЗ.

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

KNOWLEDGE: MMP-текстуры Nival хранят строки снизу вверх (для людей и апскейла PNG переворачиваются, EXP-0023); красивые игровые курсоры — таблица `UICursors` (0x71) → `UITextures`; Lossless Scaling подключает только встроенные масштабировщики (LS1, FSR, NIS, SGSR, Bicubic CAS, xBR, Integer, Anime4K), своих моделей не берёт; движок Upscayl запускает только классические ESRGAN-модели. Записано в `HOUSE_RULES.md` §6, [плане 30](plans/30_upscale_pipeline.md), идее 02.

KNOWLEDGE: в опубликованном наборе Nival нет русской текстовой базы: `upstream/Complete/game.db` — 467 454 латинских строк UTF-16 и 283 кириллических; русские только `Soft/Andy/RussianGold` (exe, звуки), `RussianPatch1` и озвучка `Complete/VOICEOVER/Russian`. «Часовые» (`sentinels.db`, 87 865 кириллических строк) — русские, но это отдельная игра 2004 года с модом Redesigned: другой заголовок базы, своя кампания; Reconstruction читает `game.db` Silent Storm v1.2 (Steam), подмена `sentinels.db` запуском не проверялась. Нативная сборка Reconstruction без `-nosound` падает «Failed to set display mode». У владельца есть GOG Silent Storm Gold 1.2 с русской `game.db` того же формата: с ней наша нативная сборка показывает Entrance по-русски («Меню», «Задания», «НАЧАТЬ БОЙ», «Фриц», «Рокко», «Клаус»; кадр — `assets-local/reference/native-entrance-hud-ru-2026-12-06.png`, локально). Записано в `HOUSE_RULES.md` §5–6.

KNOWLEDGE: расход агента растёт как «потоки × запросы × контекст на запрос»; модель и усилие на него почти не влияют (Sol xhigh ≈ 90–95 млн/ч, Astra medium ≈ 97 млн/ч в одном потоке). Записано в `EXPERIENCE.md` EXP-0022 и `HOUSE_RULES.md` R4. Журналы Codex `~/.codex/sessions/ГГГГ/ММ/ДД/*.jsonl` хранят сообщения владельца дословно — по ним восстанавливаются незаписанные решения.
