<a name="english"></a>

<h2 align="center">Krinik-Retribution</h2>

<p align="center"><b>Porting the Silent Storm engine to the browser</b><br>
C++ · WebAssembly · WebGPU · Desktop and touch input</p>

<p align="center">
  <a href="#english"><img src="https://img.shields.io/badge/English-2C7BE5?style=for-the-badge" alt="English"></a>
  &nbsp;
  <a href="#russian"><img src="https://img.shields.io/badge/Русский-C0392B?style=for-the-badge" alt="Русский"></a>
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-yellow.svg" alt="License: MIT"></a>
  <img src="https://img.shields.io/badge/core-C%2B%2B20-00599C.svg" alt="Core: C++20">
  <img src="https://img.shields.io/badge/rendering-WebGPU-FF1A8C.svg" alt="Rendering: WebGPU">
  <a href="https://github.com/MikalaiKryvusha/KAIF"><img src="https://img.shields.io/badge/framework-KAIF-7F52FF.svg" alt="Framework: KAIF"></a>
</p>

[Читать по-русски →](#russian)

Krinik-Retribution brings existing C/C++ and Lua 4.0 engine code into a browser runtime. The port stages
selected modules for Emscripten and implements WebGPU behind the engine's NGfx interface. The browser is
the primary target, with Android as an additional platform. [Master plan](MASTER_PLAN.md)

### Current state

[Interactive port map](reports/port-map/index.html) · [Coverage evidence](reports/port-map/evidence.json)

The browser harness checks WebGPU startup and input at DPR 1, 1.25, and 2. Win32 and Chromium agree on the
SHA-256 of FileIO record 67 and the Lua 4.0 script results for the authored fixtures.
The staged `ModulateRegister` and `CopyRegister` calls run through EmdawnWebGPU.
Chromium draws the terrain, scenery and three-person party from an Entrance save. The local build loads
the original interface frames, stance icons and cursor, and renders the selected fighter's portrait in WebGPU.
Crouching changes Fritz's AP from 53 to 52. The browser checks that the current stance command and its
animation give the same result at render targets of 30 and 600 FPS on a controlled timeline.
In the Win32 Entrance mission, a step to an adjacent cell cost one action point. With local game data,
the browser build reads the original startup config and opens the main menu. The scene loader receives
the confirmed hero, difficulty and starting zone records for both campaigns. The browser draws the intro
terrain and submits scenery draws to WebGPU while Lua waits for the engine to process interface event 1.
The Win32 Axis reference reached the opening dialogue. Its hero selection screen showed all six figures on the pavement, with the wall and flags behind them.
[Browser campaign startup](testcases/reports/2026-12-10_browser_main_menu.md) · [Win32 dialogue](bugs/12_native_campaign_start_lua_names.md) · [Hero selection](bugs/14_native_hero_selection_floor.md)

[Status](STATUS.md) · [Original interface](testcases/reports/2026-12-10_native_cursor_shortcuts.md) · [Party](testcases/reports/2026-12-10_native_party_tabs.md) · [Frame cadence](testcases/reports/2026-12-10_browser_render_cadence.md) · [Native movement test](testcases/reports/2026-12-10_native_movement_control.md) · [SSKR concepts](design/concepts)

### Port coverage

The map tracks gameplay systems and individual source files. Green marks a ported item, yellow marks work in progress, and red marks work still to do.

[![Gameplay systems in the Silent Storm browser port, with the tactical camera selected](docs/port-map/gameplay-en.png)](docs/port-map/gameplay-en.png)

<details>
<summary>View coverage of the original Lua source files</summary>

[![Reconstruction's Script directory with the Lua parser selected and its verification report shown](docs/port-map/lua-en.png)](docs/port-map/lua-en.png)

</details>

### Build and run

The [developer console](docs/developer-console.md) can operate a running game from the terminal or MCP. Start a visible Axis campaign with `npm run dev:game -- start axis` and list the available engine methods with `npm run dev:game -- call help`.

The current Windows toolchain is registered in `tools/toolchain.mjs`. Check it before building:

```bash
npm run doctor
npm run test:native
npm run build:web
```

Serve the generated page:

```bash
python -m http.server --directory build/web 8000
```

Open `http://localhost:8000`. A browser with WebGPU is required.

Run the browser verification in Git Bash:

```bash
KR_BROWSER_HEADED=1 npm run test:browser
```

Use the headed run on Windows when headless Chromium cannot provide a WebGPU adapter. It checks startup,
mouse and wheel input, and browser-emulated touches and pinches. Screenshots go to `build/`. With
`Silent-Storm-Reconstruction/` at `37357c5`, run `npm run lint` to check the adapters. Run
`node tools/test-port-fileio.mjs --wasm`, `node tools/test-port-lua.mjs`, or `node tools/test-ngfx-wasm.mjs`
to verify the individual modules.

### Project map

| Path | What lives there |
|---|---|
| `core/` | platform-independent C++ state and behavior |
| `platform/web/` | Emscripten, input and the WebGPU frame path |
| `web/` | the HTML canvas shell |
| `tests/` | Catch2 and Playwright verification |
| `port/` | scoped probes of upstream modules |
| `tools/` | toolchain, build, Kimi hooks and voice integration |
| `design/` | the KUIPS screen-flow workspace |
| `researches/` | source-tree and tooling evidence |

### Sources and licence

The new project code is licensed under [MIT](LICENSE). Silent Storm belongs to Nival. Original game assets and
third-party source trees keep their own licences and are not relicensed by this repository. The native reference
checkouts are separate repositories and are not distributed as part of Krinik-Retribution.

Author: Mikalai Kryvusha (Krinik). The project uses KAIF 2.11 and Superpowers. Start a Codex session with
`$resume` or a Kimi Code session with `/skill:resume`.

---

<a name="russian"></a>

<h2 align="center">Krinik-Retribution</h2>

<p align="center"><b>Перенос движка Silent Storm в браузер</b><br>
C++ · WebAssembly · WebGPU · Ввод мышью и касаниями</p>

<p align="center">
  <a href="#english"><img src="https://img.shields.io/badge/English-2C7BE5?style=for-the-badge" alt="English"></a>
  &nbsp;
  <a href="#russian"><img src="https://img.shields.io/badge/Русский-C0392B?style=for-the-badge" alt="Русский"></a>
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/лицензия-MIT-yellow.svg" alt="Лицензия: MIT"></a>
  <img src="https://img.shields.io/badge/ядро-C%2B%2B20-00599C.svg" alt="Ядро: C++20">
  <img src="https://img.shields.io/badge/рендер-WebGPU-FF1A8C.svg" alt="Рендер: WebGPU">
  <a href="https://github.com/MikalaiKryvusha/KAIF"><img src="https://img.shields.io/badge/фреймворк-KAIF-7F52FF.svg" alt="Фреймворк: KAIF"></a>
</p>

[Read in English →](#english)

Krinik-Retribution переносит существующий код движка на C/C++ и Lua 4.0 в браузер. Выбранные модули
готовятся к сборке через Emscripten, а WebGPU подключается за интерфейсом NGfx. Основная платформа —
браузер, дополнительная — Android. [Мастер-план](MASTER_PLAN.md)

### Текущее состояние

[Открыть цветную карту переноса](reports/port-map/index.html) · [Реестр подтверждений](reports/port-map/evidence.json)

Браузерный стенд проверяет запуск WebGPU и ввод при DPR 1, 1,25 и 2. В Win32 и Chromium совпали SHA-256
записи 67 из тестового архива и результаты контрольных скриптов Lua 4.0.
Вызовы `ModulateRegister` и `CopyRegister` выполняются через EmdawnWebGPU.
Chromium рисует рельеф, окружение и трёх бойцов из сохранения Entrance. Локальная сборка загружает
оригинальные рамки интерфейса, значки стойки и курсор. Портрет выбранного бойца отрисовывается через WebGPU.
При приседании очки действия Фрица меняются с 53 на 52. На управляемой временной шкале браузерный тест
подтверждает одинаковый результат команды и анимации при лимитах 30 и 600 FPS.
В миссии Entrance в Win32 шаг в соседнюю клетку стоил одного очка действия. Браузерная сборка с локальными
данными игры читает исходную конфигурацию запуска и открывает главное меню. Для обеих кампаний
загрузчик получает выбранного героя, сложность и запись стартовой зоны. Браузер рисует рельеф вступления
и передаёт команды отрисовки окружения в WebGPU, пока Lua ждёт обработки события интерфейса 1. В контрольном запуске Win32 за Ось
на экране выбора героя появились все шесть фигур на площадке. За ними видны стена и флаги. Кампания дошла до вступительного диалога.
[Запуск кампании в браузере](testcases/reports/2026-12-10_browser_main_menu.md) · [Диалог в Win32](bugs/12_native_campaign_start_lua_names.md) · [Выбор героя](bugs/14_native_hero_selection_floor.md)

[Статус](STATUS.md) · [Оригинальный интерфейс](testcases/reports/2026-12-10_native_cursor_shortcuts.md) · [Отряд](testcases/reports/2026-12-10_native_party_tabs.md) · [Частота кадров](testcases/reports/2026-12-10_browser_render_cadence.md) · [Проба движения в Win32](testcases/reports/2026-12-10_native_movement_control.md) · [Концепции SSKR](design/concepts)

### Карта переноса

Карта показывает, какие механики и исходные файлы уже работают в браузере. Зелёным отмечено перенесённое, жёлтым — то, над чем идёт работа, красным — то, что ещё предстоит перенести.

[![Игровые механики браузерного порта Silent Storm, открыта карточка управления тактической камерой](docs/port-map/gameplay-ru.png)](docs/port-map/gameplay-ru.png)

<details>
<summary>Посмотреть, какие исходники Lua уже перенесены</summary>

[![Каталог Script из Reconstruction, открыта карточка синтаксического анализатора Lua со ссылкой на проверку](docs/port-map/lua-ru.png)](docs/port-map/lua-ru.png)

</details>

### Собрать и запустить

[Пульт разработчика](docs/developer-console.md) даёт доступ к работающей игре из терминала и через MCP. Команда `npm run dev:game -- start axis` открывает видимую кампанию за Ось, а `npm run dev:game -- call help` показывает доступные методы движка.

Текущая цепочка инструментов Windows записана в `tools/toolchain.mjs`. Проверьте её перед сборкой:

```bash
npm run doctor
npm run test:native
npm run build:web
```

Запустите локальный сервер для полученной страницы:

```bash
python -m http.server --directory build/web 8000
```

Откройте `http://localhost:8000`. Нужен браузер с поддержкой WebGPU.

Запустите браузерную проверку в Git Bash:

```bash
KR_BROWSER_HEADED=1 npm run test:browser
```

На Windows запускайте проверку с окном браузера, если Chromium без окна не предоставляет адаптер WebGPU.
Тест проверяет запуск, мышь, колесо, эмулированные касания и щипки. Снимки сохраняются в `build/`.
С копией `Silent-Storm-Reconstruction/` на коммите `37357c5` запустите `npm run lint` для проверки адаптеров.
Чтобы проверить отдельные модули, запустите `node tools/test-port-fileio.mjs --wasm`,
`node tools/test-port-lua.mjs` или `node tools/test-ngfx-wasm.mjs`.

### Карта проекта

| Путь | Что там находится |
|---|---|
| `core/` | состояние и поведение на C++ без зависимости от платформы |
| `platform/web/` | Emscripten, ввод и вывод кадров через WebGPU |
| `web/` | HTML-оболочка с canvas |
| `tests/` | проверки через Catch2 и Playwright |
| `port/` | отдельные проверки модулей из исходных проектов |
| `tools/` | цепочка инструментов, сборка, хуки Kimi и голосовая интеграция |
| `design/` | рабочая область схемы экранов KUIPS |
| `researches/` | материалы об устройстве исходного кода и выборе инструментов |

### Исходники и лицензия

Новый код проекта распространяется по [MIT](LICENSE). Silent Storm принадлежит Nival. Оригинальные ресурсы игры и
сторонние деревья исходников сохраняют собственные лицензии; этот репозиторий не меняет их условия. Эталонные
нативные проекты хранятся в отдельных репозиториях и не входят в поставку Krinik-Retribution.

Автор — Николай Кривуша (Krinik). В проекте используются KAIF 2.11 и Superpowers. Начни сеанс Codex
командой `$resume`, а сеанс Kimi Code — командой `/skill:resume`.
