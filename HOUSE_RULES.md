# Домашние правила — Krinik-Retribution

> Уровень 4 таксономии документов (`AGENT_GUIDE.md`): местный закон этого проекта. `AGENT_GUIDE.md`
> отвечает, КАК агент работает (метод KAIF); этот файл — С ЧЕМ он работает здесь: правила владельца,
> внешние системы, стенды, досье машины, маршруты и инструменты. `/resume` читает его на входе в сессию.

**Создан:** 2026-11-21 · **Владелец:** Mikalai Kryvusha · **Перенесено из гайда:** пока ничего

## 1. Постоянные правила владельца

### R1. Инструменты хранить в `D:\work\ai_sandbox\_tools\` (или выше, в `D:\work\ai_sandbox\`)

1. Ставь любой новый инструмент (SDK, компилятор, утилиту) в `D:\work\ai_sandbox\_tools\<имя>`.
2. Перед установкой ищи уже установленное: `_tools\`, `D:\work\ai_sandbox\`, Visual Studio, PATH.
3. Ссылайся на инструмент из проекта по абсолютному пути (таблица §6), не копируй его в репозиторий.
- **Исключение:** зависимости сборки, которые CMake скачивает сам (Catch2 через FetchContent), живут в `build/`.

[OWNER] 2026-11-21 · `GOAL.md` → «Инструменты для работы храним в» · коммит `af47732`

### R2. Задавай геометрию интерфейса в виртуальных пикселях

Рассчитывай раскладку, размеры элементов и области нажатия в логических координатах интерфейса.
Преобразуй координаты ввода в ту же систему. Физические пиксели используй для растеризации.
Проверяй масштабирование интерфейса при изменении выбранного разрешения игры.

`[OWNER]` 2026-12-06 00:12 +03:00 · исходные сообщения в коммите `79f0743`

### R3. Выбирай отдельные технические решения для нашего проекта

Используй чужой проект как источник решений для конкретной задачи Krinik-Retribution. Запиши,
что берёшь и откуда. Проверь результат в нашей сборке и сохрани за Krinik решения о том, как устроена игра.

`[OWNER]` 2026-12-06 00:56 +03:00 · исходные сообщения в коммите `16f976e`

### R4. Работай экономно по токенам и по умолчанию в одном потоке

На этой машине параллельно работает агент Oblivion. Запуски игр могут пересекаться. Для SSKR используй собственные процессы, профили и порты. Для проверок предпочитай ввод Playwright и сохранённые эталоны Win32. Системный ввод и захват переднего плана требуют свободного рабочего стола.

Когда владелец наблюдает за игрой, показывай проверяемое действие в видимом окне SSKR. Мышь Playwright направляй в страницу игры. Для повторной автоматической проверки доступен headless Chromium с WebGPU.

Каждый запрос к модели заново отправляет весь контекст чата. Расход растёт как «потоки × запросы × контекст».
Модель и уровень усилия влияют на него слабо. Поэтому:

1. Веди работу в одном потоке. Это относится и к автономным циклам (`dayloop`, `nightloop`, `autoloop`, `guarded-loop`). Слова навыков «не жалей токены» и «запускай параллельных субагентов» здесь не действуют.
2. Если параллельность действительно нужна, дай субагенту короткое ТЗ на чистом контексте по шаблону `.kaif/_subagent-brief-template.md`. Ветку с полной копией разговора не запускай.
3. Во всей сессии одновременно допускается максимум один субагент, включая вложенные вызовы. В Codex для субагента используй `gpt-6.2-astra` с усилием `high`. Перед запуском напиши в чате, сколько потоков будет жить и какой у них контекст.
4. Перед входом в автономный цикл и перед запуском субагента посмотри расход за день: `python -I tools/codex_token_usage.py`.
5. Читай файлы срезами: поиском и диапазоном строк. Обрезай вывод команд до нужных строк.
6. Длинный чат на естественной границе работы закрывай передачей (`end-chat-soft`) и продолжай в новом. Каждый следующий запрос в длинном чате дороже предыдущего.
7. В автономном цикле слушай хук переполнения контекстного окна: по его сигналу доводи работу до границы и закрывай чат передачей. Слова циклов «переполнение контекста — не повод остановиться» здесь не действуют. Исключение — только когда владелец явно сказал работать без остановки и игнорировать хук переполнения.
8. Периодически перечитывай канон экономно: срез, нужный задаче, а не весь канон. При переполненном контексте чата не перечитывай, закрывай чат передачей.

Почему: EXP-0022. Утром 6 декабря четыре потока Codex за час израсходовали ≈ 403 млн токенов, недельный лимит упал с 40 % до 0 %. Улучшение для KAIF — [#219](https://github.com/MikalaiKryvusha/KAIF/issues/219).

`[OWNER]` 2026-12-06 12:11, 12:13 и 12:22 +03:00 · дословно в `researches/14_owner_ui_direction.md` (коммит `daed126` и следующие) · пункты 4–6 — `[AI]` способы исполнения

### R5. Отправляй сигналы в KAIF сразу и без разрешения

1. Тикет о дефекте KAIF (`bugs/KAIF/*.md`) и отчёт об обновлении KAIF (`reports/KAIF_UPDATES/*.md`) отправляй в источник KAIF тем же движением, каким написал: `node .kaif/kaif-core.mjs report <файл>`.
2. Повтор уже известного класса — комментарий «+1, воспроизведено на vX.Y» в существующем issue: `gh issue comment <N> --repo MikalaiKryvusha/KAIF --body-file <файл>`.
3. Владельца об отправке не спрашивай и не пиши «ждёт разрешения». Увидел в `node .kaif/kaif-core.mjs check` строку `undelivered KAIF` — отправь в том же ходе.

Исключений нет. Канон KAIF говорит то же самое (`AGENT_GUIDE.md` → Git workflow, исключение для KAIF); 5 и 6 декабря его нарушили дважды — KAIF [#65](https://github.com/MikalaiKryvusha/KAIF/issues/65), комментарий от 2026-12-06.

`[OWNER]` 2026-12-06 12:28–12:29 +03:00 · дословно в `researches/14_owner_ui_direction.md`

### R6. Зови владельца голосом, когда требуется его участие

Продолжай автономную работу по согласованному направлению. Когда нужна помощь Николая или решение уровня владельца, подготовь короткое обращение в `voice/` и произнеси его через `node tools/call-owner.mjs --file <фраза.txt> --play`. Вопрос оформи в `interviews/` и покажи через интерактивный контур `node .kaif/tools/contour/review.mjs <документ>`.

`[OWNER]` 2026-12-10 15:59 +03:00 · «работай автономно. Будет нужна помощь и решения уровня владельца - зови голосом»

`[OWNER]` 2026-12-10 18:27 +03:00 · «работай автономно. буду нужен - зови голосом. Вопросы - в интерактивном контуре.»

### R7. Переноси игровые механики по одной и обновляй карту

После проверки механики в браузере внеси результат и ссылку на прогон в `reports/port-map/evidence.json`. Обнови карту командой `npm run map:port`. Она также переснимает обзор механик и раздел исходников Lua для README. Интерактивная карта владельца открывается на русском. Для английской части README публикуй английские снимки, для русской — русские. Зелёный ставь для выполненного объёма конкретной карточки. Частичный перенос оставляй жёлтым; ещё не перенесённый пункт — красным.

`[OWNER]` · 2026-12-10 · [Слова владельца о карте и полной игре](GOAL.md), коммит `58e6c7a`.

### R8. Публикуй проверенные изменения прямо в main

После проверки коммита отправляй его обычным `git push origin main`. При расхождении истории сначала получи и согласуй изменения из `origin/main`.

`[OWNER]` · 2026-12-10, 23:43 +03:00 · «когда мы работаем - никаких PR», «сразу прямо заливаем».

### R9. Осматривай сцену камерой и используй пульт разработчика

При проверке игровой сцены сам двигай камеру к проверяемому объекту. Сделай общий план, приблизь объект, поверни камеру и прочитай кадры. Если объект отсутствует, укажи, где его искал и что увидел. Развивай прямые команды пульта для операций, которые приходится повторять, и применяй их на живом экземпляре игры.

Обычный игровой экран сохраняет оригинальный интерфейс. Статус стенда, настройки камеры и FPS, полноэкранный переключатель и другие служебные элементы размещай внутри пульта. Открывай его по F2; для планшетной проверки доступен адрес с `?dev=panel`.

Для видимого стенда используй развёрнутое окно с системным DPR. При проверке fullscreen сопоставляй признак DOM, размер экрана, буфер canvas и фактическую текстуру кадра WebGPU. Проверяй также обратный переход в окно.

`[OWNER]` · 2026-12-11, 00:17–00:20 +03:00 · «чтобы дергать разные методы игры напрямую», «развивай и активно пользуйся как разработчик игры, чтобы тебе он помогал и облегчал работу».

## 2. Внешние системы и доступ

| Система | Что агент там делает | Точка входа | Где лежат учётные данные |
|---|---|---|---|
| GitHub — репозиторий проекта | push, issues, releases (по правилам git-политики гайда) | `https://github.com/MikalaiKryvusha/Silent-Storm-Krinik-Retribution`, `gh` | системное хранилище ключей Windows (`gh auth status` → keyring) |

## 3. Стенды, окружения и устройства

| Стенд / устройство | Для чего | Как агент до него дотягивается | Известные ловушки |
|---|---|---|---|
| Браузер Chromium (Playwright) | функциональный прогон веб-сборки | `npm run test:browser`, для вступления `node tests/browser_mvp.mjs --intro` | Полный Chromium (канал `chromium`) в headless-режиме получает адаптер NVIDIA. У отдельного Headless Shell в этом окружении адаптер отсутствовал. |
| Нативное ядро C++ (Catch2) | проверки платформонезависимой логики | `npm run test:native` | Хук KAIF распознаёт этот запуск для `core/` и C++-файлов в `tests/`. Для `platform/web/` и `web/` он распознаёт браузерный прогон. |
| FileIO из Reconstruction | чтение авторской записи 67 и обработка ошибок | `node tools/test-port-fileio.mjs --wasm` | Win32 Release и headless Chromium. Без `--wasm` запускается только Win32. Отчёты подготовки находятся в `build/port-fileio-probe/`. |
| Lua 4.0 из Reconstruction | сравнение вычисления и ошибки синтаксиса | `node tools/test-port-lua.mjs` | Win32 Release и headless Chromium. Отчёты подготовки находятся в `build/port-lua-probe/`. |
| Эталон регистра WebGPU | пиксели индексированного прямоугольника и контроль пропущенного ресурса | `node tools/test-ngfx-reference.mjs` | Headed Chromium. Прямое чтение пикселей цели 64×64 и снимки её содержимого в `build/ngfx-reference/`. |
| NGfx через EmdawnWebGPU | вызов `ModulateRegister` из закреплённого staging и чтение результата | `node tools/test-ngfx-wasm.mjs` | Headed Chromium. Обвязка ждёт сигнала из колбэка валидации или чтения GPU, отчёты подготовки лежат в `build/port-ngfx-probe/`. |
| Сравнение виртуальных раскладок | геометрия, события мыши и касания, изменение DPR и raster scale | `node tools/test-virtual-layout.mjs` | Headless Chromium. Парные снимки и размеры для каждого случая записываются в `build/layout-comparison/`. |
| Установленные Silent Storm: Sentinels — Redesigned | наблюдение нативного запуска и игрового кадра | `SENTINELS.EXE -windowed` из `D:/Games/Silent Storm - Sentinels - Redesigned - 2.26e` | Отдельная установленная версия. Прогон и условия — в `testcases/reports/2026-12-06_native_source_baseline.md`. |

**Снимки на общем рабочем столе.** Для веб-прогона снимай страницу через Playwright. При нативной
съёмке сверь PID и активное окно, ограничь снимок границами своего окна и проверь кадр. Если в
верхнем левом углу работает эмулятор читалки другого агента, перемести своё окно в свободную область.
Сверено с владельцем 2026-12-06 01:05 +03:00.

## 4. Досье окружения — факты машины

> **Досье окружения.** Снято: `2026-11-21` · Пересъёмка: `/refresh-context` → шаг досье (перезапусти
> пробы из колонки 3 и перепиши значения и эту дату) · **Устаревание: факты старше четырёх недель —
> ГИПОТЕЗЫ, перепроверь перед опорой на них.**

| Факт | Значение | Проба |
|---|---|---|
| ОС | Windows 11 Pro 10.0.26200 | `ver` |
| CPU / RAM / GPU | AMD Ryzen 7 5700G (8 ядер / 16 потоков) · 32 ГБ · NVIDIA GeForce RTX 5070 Ti, драйвер 621.01 | `Get-CimInstance Win32_Processor` · `nvidia-smi` |
| Диски | D: ≈ 72 ГБ свободно из 954 (93 % занято; проба 2026-12-06) · C: ≈ 223 ГБ свободно (проба 2026-11-21) | `df -h /c /d` |
| Оболочки | Git Bash (основная для агента) · Windows PowerShell 5.1 | — |
| Кодировка консоли | cp866 (OEM); PowerShell `[Console]::OutputEncoding` = cp866 | `chcp` |
| Локаль | PowerShell `ru-RU`; Git Bash `LANG` не задан | `(Get-Culture).Name` · `echo $LANG` |
| Среды выполнения | Node 24.15.0 (PATH) · Node 24.22.2 (`_tools\node24`) · Python 3.14.4 · Java (OpenJDK) 25.0.5.1 · git (mingw64) | `node -v` · `python --version` · `java -version` |
| Сборка C++ | MSVC 14.44 (VS 2022 Community) · CMake 3.31.6 и Ninja 1.12.1 из VS · Windows SDK 10.0.26100 | см. §6 |
| `tar` / `curl` / `find` в Git Bash | `/usr/bin/tar` (GNU tar 1.35) · `/mingw64/bin/curl` · `/usr/bin/find` | `type tar curl find` |
| Политика переводов строк | `core.autocrlf=true` · credential helper `manager` | `git config --get core.autocrlf` |
| Пакетные менеджеры | winget 1.29 · Chocolatey · npm | `winget --version` |
| Node и пути Git Bash | Windows-`node` не понимает пути вида `/c/...` — передавай `C:/...` | (урок этой сессии) |

## 5. Маршруты, рецепты и соглашения — указатель своей работы

| Поверхность | Где лежит работа | Что покрывает |
|---|---|---|
| Push и авторизация на GitHub | `gh` (keyring, протокол https) — `gh auth setup-git` при сбое | non-fast-forward → `git pull --rebase` → повтор (`AGENT_GUIDE.md` → «Push / GitHub authentication») |
| Вложенные клоны `upstream/`, `silent-storm-port/`, `Silent-Storm-Reconstruction/` | лежат в папке проекта как локальный референс и источник технических решений (R3); в наш git не входят (`.gitignore`) | их локальные хвосты прячем в их собственном `.git/info/exclude`; VS Code их не сканирует — локальный `.vscode/settings.json` (исключён через `.git/info/exclude`). `[OWNER]` 2026-12-06 12:53–12:54 +03:00: «мы же их к себе в проект не несём» · «а локально тут просто в папке держим, как референс» · «и источник полезных технических наработок» |
| Лицензионная копия владельца: GOG Silent Storm Gold 1.2 | `D:\Games\Silent Storm Gold\` — `Silent Storm\` (русская `game.db`, формат v1.2 как у `upstream/Complete`, шрифты побайтно те же), `Silent Storm Sentinels\`, `Silent Storm Mods\` (моды трёх игр — для идей) | локальный источник русских данных и идей; в git не входит. Русская база подключается к нативной сборке ключом `-GameDb`. `[OWNER]` 2026-12-06 12:59–13:00 +03:00: «а вот D:\Games\Silent Storm Gold\» · «и D:\Games\Silent Storm Gold\Silent Storm Mods\ для идей» |
| KARTUN (`D:\work\ai_sandbox\KARTUN`, github.com/MikalaiKryvusha/KARTUN) | наш Android-апскейлер на ncnn + Vulkan с форком ncnn (первый DAT2 — UltraSharp V2 — на ncnn) | источник NCNN-моделей и решений для апскейла (R3). `[OWNER]` 2026-12-06 13:22 +03:00: «в моем GH найди KARTUN» · «мы там делали эти модели» |
| Сигнатуры WebGPU (emdawnwebgpu) | `_tools\emsdk\upstream\emscripten\cache\ports\emdawnwebgpu\emdawnwebgpu_pkg\webgpu_cpp\include\webgpu\webgpu_cpp.h` | колбэки — лямбды `(Status, Object, StringView)`; поверхность — `EmscriptenSurfaceSourceCanvasHTMLSelector` |

## 6. Инструменты этого проекта

| Инструмент | Где / команда | Для чего |
|---|---|---|
| KAIF 2.11 | `node .kaif/kaif-core.mjs <команда>` · `npm run kaif:check` · `npm run kimi:skills` | навыки в `.kaif/skills-canonical/`; валидатор читает YAML и команды в копиях для Kimi из `.kimi-code/skills/` |
| Kimi Code | проектный `AGENTS.md` · `.kimi-code/mcp.json` · `.kaif/hooks/context-window.mjs --selftest` | основная агентская среда; вход `/skill:resume`, мягкое закрытие `/skill:end-chat-soft`; окно меряется по `token_counting.measured` во время хода |
| Emscripten SDK 7.0.0 | `D:\work\ai_sandbox\_tools\emsdk` (`upstream\emscripten\emcc.exe`, конфиг `.emscripten`) | C++ → WebAssembly |
| EmdawnWebGPU (Dawn v20260423.175430) | флаг `--use-port=emdawnwebgpu` (порт кешируется в emsdk) | WebGPU из C++ (`webgpu.h` / `webgpu_cpp.h`) |
| LLVM 23.1.6 | `D:\work\ai_sandbox\_tools\clang+llvm-23.1.6-x86_64-pc-windows-msvc\bin` | clang-cl, clang-tidy, clang-format, Static Analyzer, ASan, UBSan, libFuzzer |
| Проверка C++-адаптеров | `npm run lint` | 11 авторских файлов. Формат проверяет clang-format, шесть единиц трансляции разбирает clang-tidy с флагами установленного Emscripten. |
| MSVC 14.44 + ASan | Visual Studio 2022 Community (`VC\Auxiliary\Build\vcvars64.bat`) | нативная сборка и тесты, `/fsanitize=address` |
| CMake 3.31.6 · Ninja 1.12.1 | `C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\` | система сборки |
| Catch2 v3.16.1 | CMake FetchContent (`tests/CMakeLists.txt`) | модульные тесты C++ |
| Superpowers 7.0.2 | `D:\work\ai_sandbox\_tools\superpowers` · нативный `.kimi-plugin/plugin.json`; установка `/plugins install D:/work/ai_sandbox/_tools/superpowers` | навыки процесса: brainstorming, планы, TDD, отладка, ревью; автозагрузка `using-superpowers` |
| Silero + Glass | `D:\work\ai_sandbox\tools\silero_tts\venv\Scripts\pythonw.exe -I D:\work\ai_sandbox\tools\silero_tts\say.py --file <фраза.txt>` | голосовой зов владельца; `tools/kimi-voice-hook.mjs` вызывает фоном на `PermissionRequest` |
| KUIPS 1.3.1 | `D:\work\ai_sandbox\KUIPS\bin\kuips.mjs` · MCP `kuips` в `.mcp.json` · манифест `design/flow-map/flow-map.json` | прототипирование интерфейса: экраны, переходы, снимки |
| REA 6.10.1 | `D:\work\ai_sandbox\_tools\node24\rea` (Node 24.22.2) · MCP `rea` в `.mcp.json` | MCP-набор для исследования программ (263 инструмента) |
| Ghidra 12.2 | `D:\work\ai_sandbox\_tools\ghidra\ghidra_12.2_PUBLIC` (`GHIDRA_INSTALL_DIR` для REA) | движок анализа нативных бинарников для REA |
| Playwright | пакет в `D:\work\ai_sandbox\KUIPS\node_modules\playwright`, браузеры в `%LOCALAPPDATA%\ms-playwright` | функциональный прогон в браузере, снимки |
| Ярлыки владельца на рабочем столе | «Silent Storm (GOG)» → `D:\Games\Silent Storm Gold\Silent Storm\Game.exe` · «Silent Storm Часовые (GOG)» → `…\Silent Storm Sentinels\Sentinels.exe` · «Silent Storm Часовые» → `D:\Games\Silent Storm - Sentinels - Redesigned - 2.26e\SENTINELS.EXE` · «Silent Storm (наша нативная сборка)» → `powershell -File tools/native-reference-scene.ps1 -Scene Entrance -Play -GameDb "D:\Games\Silent Storm Gold\Silent Storm\game.db"` · «Krinik-Retribution (браузер)» → `tools/play-web.cmd` | запуск версий одним кликом; все на русском, кроме надписей веб-версии. Нативная сборка открывает сразу Entrance и работает только с `-nosound`: со звуком `Game.exe` падает «Failed to set display mode» (2026-12-06) |
| Архив растровой графики (план 29) | `python -I tools/extract-raster-assets.py`, затем `python -I tools/extract-raster-assets.py --names` | все текстуры `upstream/Complete` (MMP: BGRA8, DXT1, DXT3, R5G6B5) и курсоры → `assets-local/raster/` (вне git): `original/` без изменений, `png/` — верхний мип-уровень RGBA для апскейла, `catalog.csv` и `ui-textures.csv` с названиями из `UITextures`, `png/Cursors-software/` — 27 красивых игровых курсоров из `UICursors` (системные `.cur` — в `png/res/Cursors/`). Только стандартная библиотека Python |
| Перевод README модов | `python -I tools/translate-mod-readmes.py "<папка модов>" [--dry-run] [--force]` | русские машинные копии `<имя>.ru.txt` рядом с README (txt, html, docx, doc), через Google Translate; русские оригиналы пропускает. 2026-12-06 в `D:\Games\Silent Storm Gold\Silent Storm Mods\`: 23 переведено, 15 уже на русском |
| Апскейлеры (план 30) | `C:\Program Files\Upscayl\resources\bin\upscayl-bin.exe -i <in> -o <out> -s 4 -m <папка моделей> -n <модель> -f png` (Vulkan) · `D:\work\ai_sandbox\_tools\chaiNNer\chaiNNer.exe` (0.26.1, окна) · модели `D:\work\ai_sandbox\_tools\upscale-models\` (PyTorch) и `…\ncnn\` (релиз `models` KARTUN) | апскейл текстур с отсмотром у владельца. В upscayl-bin работают классические ESRGAN (модели Upscayl, UltraMix-Balanced, NMKD-Siax); Nomos8kSC, ClearReality V1, UltraSharpV2 и V2-Lite из KARTUN падают — им нужен форк ncnn KARTUN или PyTorch-версии (лежат рядом, SHA-256 сверены с OpenModelDB) |
| Расход токенов Codex | `python -I tools/codex_token_usage.py [ГГГГ-ММ-ДД] [--since ЧЧ:ММ]` | сколько токенов съела каждая сессия Codex за день: модель, вызовы, размер контекста на запрос (EXP-0022) |

## 7. Знания о продукте

Пока нет: концепция игры Krinik-Retribution — решение владельца, ещё не принято.
