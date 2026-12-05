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

The verification harness builds for Win32 and WebAssembly and checks WebGPU and input at DPR 1 and 2.
The first pinned upstream component, zlib 1.1.3 from Reconstruction, gives matching output in Win32 and
Chromium. Work now focuses on the FileIO boundary before the engine and Lua bring-up. [Status](STATUS.md) · [Codec report](testcases/reports/2026-12-06_port_codec.md)

### Build and run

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

The headed run is used on Windows when headless Chromium cannot provide a WebGPU adapter. It checks the
console, pointer, wheel and pinch input and writes screenshots under `build/`. With the pinned Reconstruction
checkout in place, run `node tools/test-port-codec.mjs` to compare the upstream codec in Win32 and Chromium.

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

Author: Mikalai Kryvusha (Krinik). The project uses KAIF 2.10 and Superpowers. Start a Codex session with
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

Проверочный стенд собирается для Win32 и WebAssembly и проверяет WebGPU и ввод при DPR 1 и 2.
Первый компонент из закреплённой ревизии Reconstruction, zlib 1.1.3, дал одинаковый результат в Win32
и Chromium. Текущая работа — граница FileIO перед запуском движка и Lua. [Статус](STATUS.md) · [Прогон кодека](testcases/reports/2026-12-06_port_codec.md)

### Собрать и запустить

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

На Windows используется режим с окном браузера, когда Chromium без окна не предоставляет адаптер WebGPU.
Тест проверяет консоль, мышь, касание, колесо и щипок и сохраняет снимки в `build/`. Для сравнения кодека
из закреплённой копии Reconstruction запусти `node tools/test-port-codec.mjs`.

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

Автор — Николай Кривуша (Krinik). В проекте используются KAIF 2.10 и Superpowers. Начни сеанс Codex
командой `$resume`, а сеанс Kimi Code — командой `/skill:resume`.
