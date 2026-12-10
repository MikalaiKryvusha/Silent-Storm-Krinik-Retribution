# Bug 01 — Reconstruction собирается, но runtime на текущих данных не принят

**Status:** 🟡 Штатный запуск удерживает окно при наличии `res/Effects`. Действия в меню ещё не проверены · **Severity:** S2 · **Version/build:** `37357c5`, Win32 RelWithDebInfo ·
**When/context:** 2026-11-21, первая проверка исходных деревьев

## Goal vector / done when

**Type:** Achieve. Собранный Reconstruction должен пройти воспроизводимый сценарий загрузки на
совместимых данных и закрыться через harness `quit` без исключения. Текущая работа не утверждает, что
причина находится в игровом коде.

## Symptom

`Game.exe` собирается успешно. На `upstream/Versions/Current` процесс падает с access violation
`0xc0000005` после нескольких секунд; на `upstream/Complete` наблюдался ранний выход 127. Ни один
вариант не показал принятый игровой экран.

## Repro

1. Собрать `Silent-Storm-Reconstruction` как Win32 Release.
2. Запустить `build/Release/Game.exe -windowed -nosound -harness` в выбранном data root.
3. Прочитать код выхода, `_saveload.log`, `_console.log` и свежие системные события.

## Forensics

- Windows Application Error: exception `0xc0000005`, fault offset `0x0010726d` в `Game.exe` на
  `Versions/Current` (2026-11-21 13:53 +03:00).
- `Complete/game.db` имеет 34 596 563 байта; `Versions/Current/game.db` — 1827 байта. Это разные
  состояния данных, не взаимозаменяемые доказательства.
- Сборка не модифицировала исходники Reconstruction.

## Root cause / Hypotheses

Причина не установлена. Сначала проверить совместимость data root и загрузку DLL, затем снять
символический backtrace через harness; не патчить по одному offset.

## Fix plan

1. Записать минимальный data/loader inventory для каждого runtime root.
2. Запустить существующий harness на данных с полным совместимым набором и получить backtrace.
3. Открыть отдельный дефект кода только после локализации наблюдаемой причины.

## Decisions made without the owner

Использованы локальные данные из загруженного upstream; оригинальные ресурсы не опубликованы.

## Повторная проверка `37357c5` (2026-12-06)

- Сборка Win32 Release успешна. В двух зарегистрированных библиотеках Steam нет `appmanifest_254960.acf` и каталогов `Silent Storm`.
- Запуск `Game.exe -windowed -nosound -harness` с рабочим каталогом `upstream/Complete` в 00:46 +03:00 оставил процесс без окна. Windows System, событие 26, назвало отсутствующие `IMorphFile.dll` и `TriangLib.dll`.
- В 00:48 +03:00 добавили имеющийся `upstream/bin` в `PATH` только пробного запуска. Программа создала игрока и дошла до загрузки сцены. Свежий `_console.log` заканчивается предупреждением `OnEnterZone`. В `_saveload.log` наблюдается `0xC0000005`, чтение `0x0000002C`, верхний кадр `Game +0x10726D`.
- В 00:53 +03:00 повторили запуск с `-cfg build/reconstruction-idle.cfg`, где есть только комментарий. Строка выполнения файла появилась, `mainmenu` не запускался. Падение осталось на `Game +0x10726D` при чтении `0x2C`. Точка отказа общая для первого кадра меню и межмиссионного экрана.
- В 00:56 +03:00 `RelWithDebInfo` на том же наборе дал символический стек. `NUI::GetFontFormatInfo` разыменовывает отсутствующий шрифт после `GetFont` (`Main/UIML.cpp:49–50`). Упаковка этого набора держит распакованные файлы в `Complete/Fonts`, а текущий загрузчик ищет их в `res/Fonts` или `res/Fonts.res`.
- С `res/Fonts` в отдельном стенде окно `INTERMISSION` держалось и принимало `quit`. После подключения `res/Textures` и `res/LRTextures` контрольный экран отрисовал читаемый текст и курсор. [Кадр](../build/native-reconstruction-rendered.png)
- Обычное меню на этом стенде прошло прежний сбой шрифтов и завершилось с новым `0xC0000005`. После подключения `Scripts/` загрузились общие скрипты. Свежий стек завершения содержит кадры `RtlFreeHeap`, `FreeLibraryAndExitThread` и `nvspcap!QueryShadowPlayDdiShimStatus`. Наблюдение не устанавливает причину новой аварии.
- Для приёмки игрового меню нужен воспроизводимый прогон на совместимых данных. README Reconstruction указывает Steam-версию оригинальной игры. Не меняли исходники Reconstruction и настройки NVIDIA. [Отчёт запуска](../testcases/reports/2026-12-06_native_source_baseline.md)

## Повтор штатной загрузки 2026-12-10

- 18:29 +03:00. На английской базе Complete и прежних ресурсах штатный `start.cfg` запустился, процесс завершился с `0xC0000374`. С русской базой GOG на том же наборе ресурсов получен `0xC0000005`. Стек идёт от `CMainMenuInterface::Step` до `CParticlesLoader::RecalcValue` (`Main/GParticleFormat.cpp:116` в PDB).
- 18:30 +03:00. С добавленным `res/Effects` окно оставалось открыто до `quit` на обеих базах. Оба процесса вернули `0`. Прогон проверил штатную загрузку и завершение. [Протокол четырёх запусков](../testcases/reports/2026-12-10_native_main_menu_startup.md)
