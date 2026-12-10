# Пульт разработчика SSKR

Пульт вызывает игровые методы в работающем экземпляре WebAssembly. Панель в браузере, CLI и MCP используют одну команду движка `NGlobal::ProcessCommand` и возвращают состояние после вызова.

## Запуск и осмотр

Нужна сборка Entrance с данными вступительных миссий в `build/web-terrain`. Из корня проекта:

```sh
npm run dev:game -- start axis
npm run dev:game -- call help
npm run dev:game -- call scene.state
npm run dev:game -- call scene.targets
npm run dev:game -- call camera.presets
npm run dev:game -- call camera.preset 3596
npm run dev:game -- shot first-camera
```

`start` открывает видимый Chromium, проходит через меню и оставляет игру открытой. Повторный запуск подключается к той же сессии. `status` возвращает её адрес. `open allies`, `open axis`, `open entrance` и `open menu` заново открывают выбранную сцену. `stop` закрывает управляемый экземпляр.

Чтобы осмотреть улицу, прочитайте `scene.targets`, выберите ориентир и приблизьте камеру. Координаты и дистанция задаются в единицах движка. Порядок параметров `camera.set` — X, Y, Z, дистанция, наклон, поворот, затем необязательные крен и поле зрения. Углы положения камеры задаются в радианах, поле зрения — в градусах.

```sh
npm run dev:game -- call camera.frame waypoint.CAR
npm run dev:game -- call camera.set 16.875 4.375 9.921875 15 -0.8 1.15
npm run dev:game -- shot roadside
npm run dev:game -- open entrance
npm run dev:game -- call camera.frame unit.Fritz
npm run dev:game -- call unit.get
npm run dev:game -- call unit.stance crouch
npm run dev:game -- shot fritz-crouching
```

Файл PNG сохраняется в `build/game-dev/<сессия>/` после отправки следующего игрового кадра на GPU. Ответ содержит путь, номера кадров до и после съёмки, состояние миссии и положение камеры. `cameraStable` показывает, совпало ли положение камеры в двух замерах. Ракурс, заданный через `camera.set`, сохраняется до следующего ручного движения камеры. Откройте изображения, сравните объект и его окружение между ракурсами. `campaign.goals` читает задачи текущей зоны; `campaign.goal 6` добавляет цель в текущую кампанию.

## Панель в игре

В режиме `?dev=1` нажмите **F2** или кнопку **Пульт**. Введите команду и нажмите Enter. Стрелки вверх и вниз перебирают историю. Escape закрывает панель. В консоли браузера тот же вызов выглядит как `window.sskrDev.call('scene.state')`.

## MCP

Сервер `sskr-game` зарегистрирован в проектных конфигурациях Codex и Kimi. Команда для другого MCP-клиента — `node tools/game-dev.mjs mcp` из корня проекта, транспорт — stdio.

| Инструмент | Действие |
|---|---|
| `sskr_start` | Открыть игру или подключиться к уже работающей сессии |
| `sskr_status` | Прочитать состояние сессии и мира |
| `sskr_open_scene` | Начать заново в выбранной сцене |
| `sskr_command` | Вызвать игровой метод. Команда `help` возвращает имена и параметры |
| `sskr_screenshot` | Получить PNG прямо в ответе MCP и путь к локальной копии |

У каждой рабочей копии собственный локальный канал. Для отдельного стенда задайте `KR_DEV_SESSION`; функциональные тесты используют выделенную сессию. Проверка CLI и MCP — `npm run test:game-dev`, проверка панели — `node tests/browser_mvp.mjs --intro`.
