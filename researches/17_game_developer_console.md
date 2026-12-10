# Пульт разработчика SSKR

Владелец 11 декабря попросил прямой доступ к методам игры из CLI/API и предложил MCP как интерфейс агента. Разработчик сам перемещает камеру, выбирает предмет проверки, осматривает его с разных сторон и использует пульт в ходе переноса.

В Unreal команда регистрируется вместе с именем, справкой и обработчиком. Вариант обработчика с аргументами и игровым миром даёт доступ к текущей сцене. Visual Logger связывает состояние объекта с его положением и позволяет изучать происходящее в игре. [Регистрация команд](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/IConsoleManager/RegisterConsoleCommand) · [Visual Logger](https://dev.epicgames.com/documentation/en-us/unreal-engine/visual-logger-in-unreal-engine)

В нашем порте уже используется реестр `NGlobal` из `MiscDll/Commands.cpp`. Пульт передаёт команду в этот реестр и вызывает методы живого игрового экземпляра. JavaScript обращается к экспортированной функции WASM через `Module.ccall`. Описание и результаты команд доступны и консоли человека, и автоматизации. [Вызов скомпилированных функций из JavaScript](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html)

MCP предоставляет клиенту перечень инструментов и вызов с аргументами по JSON Schema. Для локального клиента подходит stdio с сообщениями JSON-RPC, разделёнными переводом строки. [Инструменты MCP](https://modelcontextprotocol.io/specification/2025-11-25/server/tools) · [Транспорты](https://modelcontextprotocol.io/specification/2025-11-25/basic/transports)
