# ЛР 3. Интерактивное управление: Facade, Mediator, Command, Chain of Responsibility

Курс «ММО РПГ с нуля», 3 семестр. Язык: C++17.

Продолжение ЛР1–2: те же поле, юниты, атрибуты, фабрики и итератор, та же база, ландшафт с Proxy,
нейтральные объекты со Strategy и Observer. Добавлено управление текстовыми командами: строка
проходит цепочку обработчиков, превращается в объект команды и выполняется через фасад,
а сценарии с несколькими объектами координирует посредник. Для команд базы добавлены минимальные
здания, склады и исследования.

## Сборка и запуск

Из корня проекта:

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Isrc $(find src -name "*.cpp") -o build/lab3 && ./build/lab3
```

Тесты (`assert`, без `-DNDEBUG`):

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Isrc tests/tests.cpp $(find src -name "*.cpp" ! -path "src/main.cpp") -o build/tests && ./build/tests
```

Главный экран — игра: слева цветная карта 20×20, справа база, здания, короткая подсказка и легенда,
снизу журнал. Игрок вводит команды, каждая строка уходит в `GameFacade::processInput`; в журнал
попадают ввод, то, что напечатали классы, и итог `✓` / `✗`. Служебные слова программы, а не игры:
`scenarios` — список сценариев 1–14 на весь экран, `new` — новый мир, `quit` — выход.
Нужен терминал примерно 105×45. Цвета — коды ANSI: работают в терминалах macOS / Linux и в Windows Terminal.

## Команды

| Команда | Обработчик | Команда-объект | Метод фасада |
|---|---|---|---|
| `create unit <тип> at <x>,<y>` | `CreateHandler` | `CreateUnitCommand` | `createUnit` |
| `move unit <id> to <x>,<y>` | `MoveHandler` | `MoveUnitCommand` | `moveUnit` |
| `attack unit <id> target <id>` | `AttackHandler` | `AttackCommand` | `attack` |
| `collect unit <id> from <id объекта>` | `CollectHandler` | `CollectResourceCommand` | `collectResource` |
| `heal unit <id> target <id>` | `HealHandler` | `HealCommand` | `heal` |
| `build <здание> at <x>,<y>` | `BuildHandler` | `BuildBuildingCommand` | `buildBuilding` |
| `research <технология>` | `ResearchHandler` | `ResearchCommand` | `research` |
| `distribute <количество> to <id здания>` | `DistributeHandler` | `DistributeResourcesCommand` | `distributeResources` |
| `produce <тип> in <id здания> [at <x>,<y>]` | `ProduceHandler` | `ProduceUnitCommand` | `produceUnit` |
| `stats [units \| buildings \| resources \| research \| objects]` | `StatsHandler` | `StatsCommand` | `getStats` |
| `stats unit <id>` | `StatsHandler` | `UnitStatsCommand` | `getUnitStats` |
| `help` | `HelpHandler` | `HelpCommand` | `help` |

Типы юнитов — шесть видов ЛР1: `swordsman`, `tank`, `bowman`, `crossbowman`, `lightcavalry`,
`heavycavalry`. Новых юнитов нет: `UnitType` — только имена для старых классов и фабрик.
Регистр не важен. ID юнитов — настоящие, сквозные на всю программу (счётчик `Unit` из ЛР1);
ID объектов — так же у `NeutralObject`; ID зданий — свои у базы: 1, 2, 3…
`stats objects` показывает ID объектов для `collect`.

Ответы на ошибки разные:
- первое слово не узнал ни один обработчик — «неизвестная команда … — help покажет список»;
- слово узнано, аргументы неверные — ошибка формата от своего обработчика, например
  `move unit abc to 1,1` → «ID юнита: ожидалось целое число, а не «abc»». Это не «неизвестная команда»;
- команда разобрана, но действие невозможно (нет ID, вне карты, нет ресурсов, клетка занята) — отказ посредника или базы.

Во всех трёх случаях мир не меняется.

## Структура

```
src/
├── main.cpp                 главный экран (игра ЛР3), сценарии 1–14
├── attributes/              Health, Armor, Attack
├── units/                   Unit (+ UnitCategory) → Infantry / Archer / Cavalry → 6 видов
├── factories/               UnitFactory + 3 фабрики (без изменений)
├── field/                   GameField + Iterator, ConstIterator
├── observer/                UnitEvent, IObserver, IObservable
├── terrain/                 Terrain, Plain, Forest, Swamp, TerrainProxy, TerrainMap
├── neutral/                 NeutralObject, TreasureChest, Trap, Altar, EnergySource
│   └── strategies/          IInteractionStrategy + 5 стратегий
├── base/                    Base, Building (+ BuildingType), Technology
├── game/                    GameMediator, GameFacade, ActionResult, Cell, UnitType, StatsSection
├── commands/                Command + команды юнитов, базы и запросов
├── handlers/                Handler, CommandError + обработчики юнитов, базы и запросов
└── ui/                      Console: цвета, карта, разметка экрана, перехват std::cout
tests/tests.cpp              модульные тесты ЛР1–3
```

Только `.h` у `UnitFactory`, `Terrain`, `IObserver`, `IObservable`, `IInteractionStrategy`, `Command`,
`CommandError`, `ActionResult`, `Cell`, `StatsSection`: в них нет кода, который нужно выносить в `.cpp`.
Команды и обработчики сгруппированы по файлам (юниты / база / запросы), но каждый — отдельный класс.

## Диаграмма классов

```mermaid
classDiagram
    class Handler {
        <<abstract>>
        -unique_ptr~Handler~ next_
        +setNext(unique_ptr~Handler~) Handler&
        +handle(Words) unique_ptr~Command~
        #keyword()* string
        #parse(Words)* unique_ptr~Command~
    }
    class Command {
        <<interface>>
        +execute(GameFacade&) ActionResult
    }
    class GameFacade {
        -GameMediator mediator_
        -unique_ptr~Handler~ chain_
        +processInput(string) ActionResult
        +createUnit() moveUnit() attack() ...
        +getStats() help()
    }
    class GameMediator {
        -GameField field_
        -TerrainMap map_
        -Base base_
        -InfantryFactory / ArcherFactory / CavalryFactory
        +createUnit() moveUnitById() attackById()
        +collectResource() heal()
        +buildBuilding() research() distributeResources() produceUnit()
    }

    GameFacade *-- GameMediator : mediator_
    GameFacade *-- Handler : chain_
    Handler *-- Handler : next_
    Handler ..> Command : создаёт
    Command ..> GameFacade : execute(game)

    Handler <|-- CreateHandler
    Handler <|-- MoveHandler
    Handler <|-- AttackHandler
    Handler <|-- CollectHandler
    Handler <|-- HealHandler
    Handler <|-- BuildHandler
    Handler <|-- ResearchHandler
    Handler <|-- DistributeHandler
    Handler <|-- ProduceHandler
    Handler <|-- StatsHandler
    Handler <|-- HelpHandler

    Command <|.. CreateUnitCommand
    Command <|.. MoveUnitCommand
    Command <|.. AttackCommand
    Command <|.. CollectResourceCommand
    Command <|.. HealCommand
    Command <|.. BuildBuildingCommand
    Command <|.. ResearchCommand
    Command <|.. DistributeResourcesCommand
    Command <|.. ProduceUnitCommand
    Command <|.. StatsCommand
    Command <|.. UnitStatsCommand
    Command <|.. HelpCommand

    GameMediator *-- GameField
    GameMediator *-- TerrainMap
    GameMediator *-- Base
    GameMediator ..> UnitFactory : factoryFor
    GameMediator ..> NeutralObject : interact
    GameMediator ..> HealStrategy : apply
    Base *-- Building : buildings_
    Base --> GameField : field_
    Base --> TerrainMap : map_
    IObserver <|.. Base
    GameField *-- Unit : cells_
    TerrainMap *-- TerrainProxy
    TerrainMap *-- NeutralObject
```

Классы ЛР1–2 внутри (`Unit` и шесть видов, атрибуты, фабрики, `Terrain` и клетки, объекты и стратегии,
`UnitEvent`) не изменились — их диаграмма в README ЛР2.

Путь одной строки:

```
"move unit 3 to 5,6"
  → GameFacade::processInput      слова в нижнем регистре
  → chain_->handle(words)         Create: «не моё» → Move: «моё»
  → MoveHandler::parse            форма, числа, клетка; ошибка — CommandError
  → MoveUnitCommand{3, (5,6)}     объект команды с параметрами
  → command->execute(facade)      → GameFacade::moveUnit
  → GameMediator::moveUnitById    поиск по ID, границы карты
  → GameMediator::moveUnit        прежний ход ЛР2: скорость, TerrainProxy, поле, объект на клетке
```

## Контракт

| Что | Правило |
|---|---|
| Урон | `max(0, (атака + бафф алтаря + исследование) − (броня + бафф + исследование + бонус клетки цели))`, считается только в `Armor::reduceDamage`. Посредник и фасад урон не считают |
| Позиция | источник истины — сетка `GameField`; посредник находит юнита по ID и вызывает прежний ход по координатам |
| Занятость | в клетке не может быть двух из: база, здание, юнит, объект. `Base::occupies` — база или здание |
| Отказ | сначала все проверки, потом одно изменение: отказ не двигает юнита, не списывает ресурсы, не занимает лимит, не создаёт здание |
| Ресурсы | один учёт в `Base`: свободные + склады зданий. `distribute` перекладывает, сумма `totalResources()` не меняется |
| Кто платит | `create` и `build` — свободные ресурсы базы; `produce` — склад здания; `research` — склад кузницы |
| Исследование | флаг в `Base`; бонус считается заново из набора и задаётся юнитам (`setUpgradeBonus`), а не прибавляется. Его получают и живые, и будущие юниты; показ статистики ничего не меняет |
| Лечение | `heal` — соседа (расстояние 1), +25 через прежнюю `HealStrategy`; максимум держит `Health`; здорового не лечит |
| Сбор | `collect` — юнит на клетке объекта или рядом; только объект с `givesResources()` (сундук); повторно сундук не даёт ничего |
| Производство | юнит появляется на соседней с зданием клетке: на указанной (`at x,y`) или на первой свободной справа / снизу / слева / сверху |
| ID | юнит — счётчик `Unit` (ЛР1), объект — счётчик `NeutralObject`, здание — счётчик базы. Номер юнита не переиспользуется, даже если юнита не поставили |

Единицы: всё целое (`int`), округлений нет.

| Здание | Значок | Цена | Что делает |
|---|---|---|---|
| `barracks` казарма | `k` | 60 | производит пехоту: `swordsman`, `tank` |
| `range` стрельбище | `r` | 60 | производит лучников: `bowman`, `crossbowman` |
| `stable` конюшня | `s` | 80 | производит конницу: `lightcavalry`, `heavycavalry` |
| `forge` кузница | `f` | 50 | открывает исследования, платит за них своим складом |

| Технология | Цена | Бонус всем юнитам базы |
|---|---|---|
| `attack_upgrade` | 50 | атака +5 |
| `armor_upgrade` | 40 | броня +5 |

База: одна, в `(0, 0)`; стартовые ресурсы 200, юнит стоит 50. Ландшафт, объекты, скорость видов —
как в ЛР2.

## Паттерны

| Паттерн | Роли → классы | Зачем |
|---|---|---|
| Фасад | Facade → `GameFacade`; подсистема → `GameMediator` и через него классы ЛР1–2 | единственный вход для UI и команд; сам не считает урон, ресурсы и эффекты, только передаёт посреднику, ловит ошибки разбора и оформляет статистику |
| Посредник | Mediator → `GameMediator`; коллеги → `GameField`, `TerrainMap`, `Base`, `NeutralObject`, фабрики | сценарии из нескольких объектов («юнит + сундук + база», «здание + фабрика + поле + Proxy + Observer») собраны в одном месте; коллеги посредника не знают, связь односторонняя, циклов владения нет |
| Команда | Command → `Command`; ConcreteCommand → 12 классов; Receiver → `GameFacade`; Client → обработчики | каждое действие — объект с параметрами; `execute` только вызывает метод фасада, бизнес-логики в команде нет; у команды нет ссылки на посредника |
| Цепочка обязанностей | Handler → `Handler` (`next_`, `setNext`, `handle`); ConcreteHandler → 11 обработчиков | каждый узнаёт своё первое слово или передаёт дальше; неверные аргументы — `CommandError`, неизвестное слово — `nullptr` в конце цепочки; `help` собирается из `usage()` всех звеньев |

Прежние паттерны участвуют в реальных вызовах команд: фабричный метод — `create` и `produce`;
итератор (`ConstIterator`) — `stats units`; Observer — каждое создание, урон и гибель доходят до базы;
Proxy — проходимость, скорость и защита клетки в `create`, `move`, `attack`, `produce`;
Strategy — `collect` (`ResourceStrategy` сундука) и `heal` (`HealStrategy`).

Почему `GameController` стал `GameMediator`: он с ЛР2 уже связывал поле, карту и базу; в ЛР3 он
получил новые сценарии и переименован под свою роль. Методы по координатам из ЛР2 остались — на них
работают сценарии 6–9.

Почему методы фасада похожи на методы посредника: подсистема одна, и фасад её закрывает, а не
дублирует. У фасада есть то, чего нет у посредника (`processInput`, цепочка, `getStats`, `help`), у
посредника — то, чего нет у фасада (ход и атака по координатам, `placeObject`).

Отличие от примера ТЗ: `Handler::handle` получает уже разбитые слова, а не строку — разбивка одна
на всю цепочку. Ошибку аргументов обработчик бросает как `CommandError`, фасад ловит её в одном месте.
Числа разбираются `std::from_chars` целиком: `12abc` — ошибка, а не 12.
История команд и undo не реализованы (необязательное расширение).

## Владение

| Кто | Чем владеет | Как |
|---|---|---|
| `main` | `GameFacade` | `unique_ptr` — чтобы пересоздать мир командой `new` |
| `GameFacade` | посредником; первым звеном цепочки | по значению; `unique_ptr<Handler>` |
| `Handler` | следующим звеном | `unique_ptr<Handler> next_` — вся цепочка удаляется с первым звеном |
| `processInput` | объектом команды | `unique_ptr<Command>` на время одной строки |
| `GameMediator` | полем, картой, базой, тремя фабриками | по значению; копирование запрещено — база держит ссылки на поле и карту |
| `Base` | зданиями; учётом ID юнитов | `vector<Building>` по значению; наружу только `const Building&` |
| `GameField` / `TerrainMap` | юнитами / клетками, прокси, объектами | `unique_ptr`, как в ЛР1–2 |

Команда получает фасад параметром `execute(GameFacade&)` и не хранит его. Ссылки и `const T&`
используются только для чтения и не переживают владельца. Новых `new` / `delete` нет.

## Было → что адаптировано → зачем → какой прежний сценарий сохранён

| Было | Что адаптировано | Зачем | Сохранено |
|---|---|---|---|
| `GameController` | переименован в `GameMediator`; добавлены действия по ID, сбор, лечение, здания, исследования, производство; три фабрики стали его полями | роль посредника; команды работают по ID, а не по координатам | ход и атака по координатам — сценарии 6–9, главный экран |
| `Base::createUnit` | проверки и размещение вынесены в `placeUnit`, оплата — у вызывающего; новый юнит получает бонус исследований | общий путь для `create` (платит база) и `produce` (платит склад) | сценарий 6: лимит, лес для Tank, клетка базы — те же отказы |
| `Base` | здания, склады, `distribute`, `research`, `occupies`, `totalResources` | команды базы; один учёт ресурсов вместо второго хранилища | Observer: гибель освобождает лимит один раз — сценарий 9 |
| проверка «клетка базы» в `moveUnit`, `placeObject`, `createUnit` | `Base::occupies`: база или здание | здание тоже занимает клетку | отказ хода на базу — сценарий 7, тест `testMoveRefusalKeepsPosition` |
| `Unit` | бонус исследований `setUpgradeBonus`, отдельно от баффа алтаря | исследование и алтарь не затирают друг друга; бонус задаётся, а не копится | алтарь не копит бонус — сценарий 8, тест `testUnitBonusNotAccumulated` |
| `NeutralObject` | стабильный ID; `givesResources()`, у сундука `true` | `collect` находит объект по ID и не «собирает» ловушку | объекты при ходе срабатывают как раньше — сценарий 8 |
| `ui/Console` | здания на карте и в легенде, бонус исследований в списке юнитов, `resultLines` для итога команды | показать новое состояние | карты и списки ЛР1–2 |
| `main.cpp` | главный экран — ввод команд вместо меню из цифр; сценарии 10–14 | главный цикл ЛР3 | сценарии 1–9 без изменений, запускаются через `scenarios` |

Не менялись: атрибуты, шесть видов юнитов, фабрики, `GameField` с итераторами, Observer, ландшафт
и `TerrainProxy`, `TerrainMap`, стратегии.

## Демонстрационные сценарии

| № | Сценарий | Что показывает |
|---|---|---|
| 1–5 | сценарии ЛР1 | фабрики, глубокое копирование, перемещение, итератор, удаление при обходе |
| 6–9 | сценарии ЛР2 | база, ландшафт и Proxy, объекты и Strategy, гибель и Observer |
| 10 | create и stats | путь строки по цепочке; `create unit swordsman at 5,5`; отказ Tank в лесу до оплаты; `stats`, `stats units`, `stats unit <id>` не меняют мир |
| 11 | ход, атака, лечение | реальные ID; ход и два отказа без смещения; урон 50 − 5 = 45; лечение 55 → 80 → 100 и отказ; гибель, повторная атака — «нет юнита», лимит освобождён один раз |
| 12 | здания, исследование, производство | `build barracks at 3,3`, `build forge`, `research attack_upgrade` — бонус у живого юнита; `stats` дважды — бонус не копится; `produce swordsman in 1` — новый юнит с бонусом, платит склад; лучник в казарме — отказ |
| 13 | сбор и распределение | `stats objects`; `collect` сундука +100; повтор события — отказ; ловушка — не источник; `distribute 50 to 1` — сумма учёта не меняется; больше, чем есть — отказ |
| 14 | ошибки и отказы | неизвестная команда, неверные аргументы, нет ID, вне карты, нет ресурсов, нет свободной позиции — снимок мира до и после совпадает |
| — | главный экран | любые команды вручную; ввод, логи классов и итог попадают в журнал |

Во всех сценариях ЛР3 каждый шаг — текстовая команда через `processInput`, а итог шага — проверка `✓` / `✗`.

## Соответствие критериям оценки

| № | Требование | Вес | Где |
|---|---|---|---|
| 1 | Управление юнитами: создание, перемещение, атака, сбор ресурсов, лечение, состояние | 10 | `create`, `move`, `attack`, `collect`, `heal`, `stats unit` — `GameMediator`, сценарии 10, 11, 13 |
| 2 | Управление базой: строительство, исследования, распределение ресурсов, производство, статистика | 10 | `build`, `research`, `distribute`, `produce`, `stats` — `Base`, `Building`, `Technology`, сценарии 12, 13 |
| 3 | Просмотр состояния: юниты, здания, ресурсы, исследования | 10 | `stats units / buildings / resources / research / objects`, `GameFacade::getStats`; панель главного экрана |
| 4 | Фасад | 15 | `game/GameFacade` |
| 5 | Посредник | 15 | `game/GameMediator` |
| 6 | Команда | 20 | `commands/` |
| 7 | Цепочка обязанностей | 20 | `handlers/`, `GameFacade::buildChain` |
