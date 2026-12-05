# ЛР 4. Полиморфизм: система журналирования

Курс «ММО РПГ с нуля», 3 семестр. Язык: C++17, компилятор g++ или clang++, без внешних библиотек.

Продолжение ЛР1–3: те же поле, юниты, фабрики, итератор, база, ландшафт с Proxy, нейтральные объекты
со Strategy, Observer, управление командами через Chain of Responsibility, Command, Facade и Mediator.
Добавлен журнал игровых событий. Получатель журнала (консоль, файл или «никуда») и формат записи
(текст, JSON, CSV) выбираются командами прямо во время игры. Игровой код при этом знает только
интерфейс `ILogger`.

## Сборка и запуск

Из корня проекта:

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Isrc $(find src -name "*.cpp") -o build/lab4 && ./build/lab4
```

Тесты (`assert`, без `-DNDEBUG`):

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Isrc tests/tests.cpp $(find src -name "*.cpp" ! -path "src/main.cpp") -o build/tests && ./build/tests
```

Главный экран — игра: слева цветная карта 20×20, справа база, здания, подсказка и легенда, снизу журнал.
Каждая строка ввода уходит в `GameFacade::processInput`. Записи журнала в консоли подсвечены по уровню:
ALERT — ярко-красным, ERROR — красным, WARNING — жёлтым (в любом из трёх форматов), записи ENV — голубым.
Служебные слова программы: `scenarios` — сценарии 1–18 на весь экран, `new` — новый мир, `quit` — выход.
Нужен терминал примерно 105×45 с поддержкой ANSI-цветов (macOS / Linux / Windows Terminal).

## Команды журнала

| Команда | Обработчик | Команда-объект | Метод фасада |
|---|---|---|---|
| `set_logger console` | `SetLoggerHandler` | `SetLoggerCommand` | `setLogger` |
| `set_logger null` | `SetLoggerHandler` | `SetLoggerCommand` | `setLogger` |
| `set_logger file <имя>` | `SetLoggerHandler` | `SetLoggerCommand` | `setLogger` |
| `set_format text \| json \| csv` | `SetFormatHandler` | `SetFormatCommand` | `setFormat` |

По умолчанию журнал пишется в консоль текстом. Смена получателя сохраняет формат: его хранит
`LoggingProxy`, а не сам логгер. Если файл открыть нельзя, команда получает отказ, а прежний
логгер остаётся работать. Сами команды `set_logger` / `set_format` в журнал не пишутся: это
настройка программы, а не игровое действие (`Command::isJournaled()` возвращает `false`).

Игровые команды ЛР3 не изменились: `create`, `move`, `attack`, `collect`, `heal`, `build`, `research`,
`distribute`, `produce`, `stats`, `help`. Полный формат — `help`.

## Что и кто пишет в журнал

Каждое событие записывает ровно один класс, поэтому дублей нет.

| Источник | Кто пишет | Что | Уровень |
|---|---|---|---|
| `USER` | `GameFacade::processInput` | строка ввода игрока до выполнения; ошибка разбора или отказ | INFO / WARNING |
| `UNIT:<вид>` | `UnitLogObserver` (подписчик юнита) | ход, атака, лечение | INFO |
| `COMBAT` | `UnitLogObserver` | полученный урон / гибель юнита | INFO / ALERT |
| `UNIT:<вид>` | `GameMediator` | сбор ресурсов с объекта | INFO |
| `BASE` | `Base` | создание и производство юнитов, здания, исследования, ресурсы, отказы | INFO / WARNING |
| `ENV` | `TerrainProxy` | запрет клетки, множитель скорости, бонус защиты | WARNING / INFO |
| `ENV` | `GameMediator` | срабатывание нейтрального объекта, повторная активация | INFO / WARNING |
| `LOGGER` | `LoggingProxy` | ошибка записи: журнал переключён на консоль | ERROR |

Юнит ничего не знает о журнале: он рассылает подписчикам события `Moved`, `Attacked`, `Damaged`,
`Healed`, `Destroyed` (Observer из ЛР2), а `UnitLogObserver` переводит их в записи. База подписывает
его вместе с собой в момент появления юнита на поле и отписывает при удалении или гибели.

## Форматы записи

Одно событие в трёх форматах:

```
[2025-05-08 14:23:01] [INFO] [USER] move unit 1 to 3,3
{"timestamp":"2025-05-08T14:23:01","level":"INFO","source":"USER","message":"move unit 1 to 3,3"}
2025-05-08 14:23:01;INFO;USER;move unit 1 to 3,3
```

- JSON: строки экранируются по RFC 8259 (`"`, `\`, управляющие символы как `\uXXXX`).
- CSV: разделитель `;`; символы `;`, `\n`, `\r` внутри полей заменяются пробелом, чтобы запись
  оставалась одной строкой с четырьмя полями.
- Текст: переводы строк в сообщении заменяются пробелом.

## Архитектура журнала

```mermaid
classDiagram
    class ILogger {
        <<interface>>
        +log(LogEvent)*
        +setFormatter(shared_ptr~const ILogFormatter~)*
    }
    class ILogFormatter {
        <<interface>>
        +format(LogEvent) string*
    }
    class LogEvent {
        -string timestamp_
        -LogLevel level_
        -string source_
        -string message_
        +getCurrentTimestamp()$ string
    }
    class LoggingProxy {
        -unique_ptr~ILogger~ currentLogger_
        -shared_ptr~const ILogFormatter~ formatter_
        +log(LogEvent)
        +setLogger(unique_ptr~ILogger~)
        +setLoggerFromString(type, fileName)
        +setFormatterFromString(type)
    }
    class ConsoleLogger {
        -ostream& out_
    }
    class FileLogger {
        -ofstream file_
    }
    class NullLogger
    class UnitLogObserver {
        -ILogger& logger_
        +onUnitEvent(UnitEvent)
    }
    class GameFacade {
        -LoggingProxy logger_
        -GameMediator mediator_
        -unique_ptr~Handler~ chain_
        +setLogger(type, fileName) ActionResult
        +setFormat(type) ActionResult
    }

    ILogger <|.. LoggingProxy
    ILogger <|.. ConsoleLogger
    ILogger <|.. FileLogger
    ILogger <|.. NullLogger
    ILogFormatter <|.. TextFormatter
    ILogFormatter <|.. JsonFormatter
    ILogFormatter <|.. CsvFormatter
    IObserver <|.. UnitLogObserver

    LoggingProxy *-- ILogger : currentLogger_
    LoggingProxy o-- ILogFormatter : formatter_ (shared)
    ConsoleLogger o-- ILogFormatter
    FileLogger o-- ILogFormatter
    ILogger ..> LogEvent : log()
    ILogFormatter ..> LogEvent : format()

    GameFacade *-- LoggingProxy : logger_
    GameFacade *-- GameMediator
    GameMediator --> ILogger : ILogger&
    Base --> ILogger : ILogger&
    Base *-- UnitLogObserver
    TerrainProxy --> ILogger : ILogger&
    UnitLogObserver --> ILogger : ILogger&
```

Связь с прежними классами: `GameMediator`, `Base`, `TerrainMap` / `TerrainProxy` и `UnitLogObserver`
получают `ILogger&` в конструкторе и не знают, какой логгер за ним стоит. Фасад передаёт им ссылку на
свой `LoggingProxy`, поэтому смена логгера не трогает ни одного игрового объекта.

### Паттерны

| Паттерн | Где | Зачем |
|---|---|---|
| Strategy / Adapter | `ILogFormatter` → `TextFormatter`, `JsonFormatter`, `CsvFormatter` | один `LogEvent` — три представления; логгер не знает формата |
| Proxy | `LoggingProxy` | постоянная точка входа для игры; подмена получателя на лету, хранение формата, переход на консоль при ошибке записи |
| Null Object | `NullLogger` | «журнал выключен» без проверок `if (logger)` в игровом коде |
| Фабричные функции | `createFormatter`, `createLogger` | строка команды → объект; неизвестный тип → `std::invalid_argument` |
| Observer (ЛР2) | `UnitLogObserver` | события юнита попадают в журнал без зависимости юнита от журнала |
| Chain of Responsibility, Command (ЛР3) | `SetLoggerHandler`, `SetFormatHandler`, `SetLoggerCommand`, `SetFormatCommand` | команды журнала идут тем же путём, что игровые |

### Владение и время жизни

- `GameFacade` хранит `LoggingProxy logger_` по значению и объявляет его **первым** полем: он создаётся
  раньше посредника и удаляется позже него, поэтому ссылки `ILogger&` в игровых объектах всегда валидны.
- `LoggingProxy` — единственный владелец получателя (`unique_ptr<ILogger>`). Старый логгер удаляется
  при `setLogger`, и только после того, как новый успешно создан (строгая гарантия исключений).
- Форматтер — `shared_ptr<const ILogFormatter>`: его по-настоящему делят прокси и текущий логгер.
- `FileLogger` — RAII: файл открывается в конструкторе (режим дозаписи), закрывается деструктором
  `std::ofstream`. Копирование и перемещение запрещены: у файла один владелец. Ошибка открытия —
  `std::runtime_error`, ошибка записи — тоже исключение; прокси ловит его и переключается на консоль.
- `LogEvent` — значение: копируется целиком и не ссылается на игровые объекты.

### Единое строковое представление

`operator<<` определён для `Unit` («Swordsman (ID=1)»), `Base` и `NeutralObject` («Сундук (ID=3)»).
Шаблон `toString` из `util/ToString.h` превращает в строку всё, у чего есть `operator<<`, поэтому одно и
то же представление используется и в журнале, и в ответах команд.

## Соответствие заданию

| Требование | Реализация |
|---|---|
| `LogEvent`: время, уровень, источник, сообщение | `logging/LogEvent.h`; время ISO 8601, `getCurrentTimestamp()` |
| Уровни INFO / WARNING / ERROR / ALERT | `enum class LogLevel`, `toString(LogLevel)` |
| Интерфейс логгера и три реализации | `ILogger`; `ConsoleLogger`, `FileLogger`, `NullLogger` |
| Три формата через общий интерфейс | `ILogFormatter`; `TextFormatter`, `JsonFormatter`, `CsvFormatter` |
| Смена логгера и формата во время игры | `LoggingProxy`, команды `set_logger` / `set_format` |
| RAII для файла | `FileLogger` + `std::ofstream`; чтение журнала в сценарии 16 — тоже через `std::ifstream` |
| Журнал действий игрока, юнитов, базы, боя, окружения | таблица «Что и кто пишет в журнал» |
| Перегрузка `operator<<` | `Unit`, `Base`, `NeutralObject` |
| Тесты | `tests/tests.cpp`, группы «ЛР4 …» |

### Отличия от буквы ТЗ (осознанные)

- Фасад хранит `LoggingProxy` по значению, а не `shared_ptr<ILogger>`: журнал у игры один, совместного
  владения нет, а игровые объекты получают ссылку.
- Форматирует получатель (`ConsoleLogger` / `FileLogger`), а прокси хранит форматтер и передаёт его
  каждому новому логгеру — поэтому формат переживает `set_logger`.
- Отдельного `CombatSystem` в проекте нет: записи COMBAT строятся из событий юнита (`Damaged`, `Destroyed`).
- `Terrain::changeType` не добавлялся: ландшафт неизменяемый с ЛР2, записи ENV даёт `TerrainProxy`.
- Команды из примеров ТЗ приведены к синтаксису ЛР3: `collect unit <id> from <id>` (gather),
  `attack unit <id> target <id>`, `build barracks at <x>,<y>`.
- Разбор журнала обратно (`parse`) не реализован — в ТЗ он необязателен.
- Имя файла журнала приводится к нижнему регистру: разбор команд ЛР3 приводит к нему всю строку.

## Сценарии ЛР4

`scenarios` → номер, дальше Enter по шагам. Каждый шаг проверяет себя (`✓` / `✗`).

| № | Что показывает | Команды |
|---|---|---|
| 15 | журнал в консоль, текст; USER → UNIT → COMBAT | `set_logger console`, `set_format text`, `create`, `move`, `attack` |
| 16 | журнал в файл `game_log.json`, JSON; файл закрывается при смене логгера | `set_logger file game_log.json`, `set_format json`, `build`, `set_logger console`, `stats` |
| 17 | ALERT при гибели юнита; `null` и обратно с сохранённым форматом | `attack` ×3, `set_logger null`, `create`, `set_logger console`, `stats` |
| 18 | смена формата на лету | `set_format csv`, `collect`, `set_format text`, `collect` |

Сценарии 1–14 — демонстрации ЛР1–ЛР3, работают как раньше.

## Структура

```
src/
├── main.cpp                 главный экран (игра), сценарии 1–18
├── attributes/              Health, Armor, Attack
├── units/                   Unit → Infantry / Archer / Cavalry → 6 видов; operator<<
├── factories/               UnitFactory + 3 фабрики
├── field/                   GameField + Iterator, ConstIterator
├── observer/                UnitEvent (Created, Moved, Attacked, Damaged, Healed, Destroyed), IObserver, IObservable
├── terrain/                 Terrain, Plain, Forest, Swamp, TerrainProxy (пишет ENV), TerrainMap
├── neutral/                 NeutralObject (+ operator<<), объекты и стратегии
├── base/                    Base (пишет BASE, + operator<<), Building, Technology
├── game/                    GameMediator, GameFacade (владеет журналом), ActionResult, Cell, UnitType, StatsSection
├── commands/                Command + команды юнитов, базы, запросов и журнала (LogCommands)
├── handlers/                Handler + обработчики юнитов, базы, запросов и журнала (LogHandlers)
├── logging/                 LogEvent, ILogger, ILogFormatter, логгеры, форматтеры, LogFactory, LoggingProxy, UnitLogObserver
├── util/                    ToString.h — шаблон toString через operator<<
└── ui/                      Console: цвета (в т.ч. уровни журнала), карта, разметка экрана, перехват std::cout
tests/tests.cpp              модульные тесты ЛР1–ЛР4
```

Файлы, которые создаёт программа (`game_log.json`, `*.log`), в репозиторий не попадают — см. `.gitignore`.
