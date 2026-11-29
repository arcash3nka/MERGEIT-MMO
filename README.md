# ЛР 2. База, ландшафт, нейтральные объекты: Observer, Proxy, Strategy

Курс «ММО РПГ с нуля», 3 семестр. Язык: C++17.

Продолжение ЛР1: те же поле, фабрики, атрибуты и шесть видов юнитов. Добавлены база,
три типа ландшафта, четыре нейтральных объекта и взаимодействие юнитов.

## Сборка и запуск

Из корня проекта:

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Isrc $(find src -name "*.cpp") -o build/lab2 && ./build/lab2
```

Тесты (`assert`, без `-DNDEBUG`):

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Isrc tests/tests.cpp $(find src -name "*.cpp" ! -path "src/main.cpp") -o build/tests && ./build/tests
```

Главный экран — песочница: слева цветная карта 20×20, справа меню и легенда, снизу журнал
последних действий. Пункты 6 и 7 показывают список сценариев ЛР1 (1–5) или ЛР2 (6–9);
выбранный сценарий идёт на весь экран, Enter возвращает назад. Нужен терминал примерно 105×45. Цвета — коды ANSI: работают в терминалах macOS / Linux и в Windows Terminal.

## Структура

```
src/
├── main.cpp                 главный экран (песочница), сценарии 1–9
├── attributes/              Health, Armor, Attack
├── units/                   Unit (+ UnitCategory) → Infantry / Archer / Cavalry → 6 видов
├── factories/               UnitFactory + 3 фабрики (без изменений)
├── field/                   GameField + Iterator, ConstIterator
├── observer/                UnitEvent, IObserver, IObservable
├── terrain/                 Terrain, Plain, Forest, Swamp, TerrainProxy, TerrainMap
├── neutral/                 NeutralObject, TreasureChest, Trap, Altar, EnergySource
│   └── strategies/          IInteractionStrategy + 5 стратегий
├── base/                    Base
├── game/                    GameController
└── ui/                      Console: цвета, карта, разметка экрана, перехват std::cout
tests/tests.cpp              модульные тесты
```

Только `.h` у `UnitFactory`, `Terrain`, `IObserver`, `IObservable`, `IInteractionStrategy`:
все их методы `= 0` или `= default`.

## Диаграмма классов

```mermaid
classDiagram
    class IObservable {
        <<interface>>
    }
    class IObserver {
        <<interface>>
    }
    class Terrain {
        <<abstract>>
    }
    class NeutralObject {
        <<abstract>>
    }
    class IInteractionStrategy {
        <<interface>>
    }
    class Unit {
        <<abstract>>
    }

    IObservable <|.. Unit
    IObserver <|.. Base
    Unit --> IObserver : observers_
    Unit *-- Health
    Unit *-- Armor
    Unit *-- Attack
    Unit <|-- Infantry
    Unit <|-- Archer
    Unit <|-- Cavalry

    GameField *-- Unit : cells_
    UnitFactory ..> Unit : создаёт

    Terrain <|-- Plain
    Terrain <|-- Forest
    Terrain <|-- Swamp
    Terrain <|-- TerrainProxy
    TerrainProxy --> Terrain : real_
    TerrainMap *-- Terrain
    TerrainMap *-- TerrainProxy
    TerrainMap *-- NeutralObject

    NeutralObject <|-- TreasureChest
    NeutralObject <|-- Trap
    NeutralObject <|-- Altar
    NeutralObject <|-- EnergySource
    NeutralObject *-- IInteractionStrategy : strategy_
    IInteractionStrategy <|.. DamageStrategy
    IInteractionStrategy <|.. HealStrategy
    IInteractionStrategy <|.. AttackBoostStrategy
    IInteractionStrategy <|.. ArmorBoostStrategy
    IInteractionStrategy <|.. ResourceStrategy

    Base --> GameField : field_
    Base --> TerrainMap : map_
    Base ..> UnitFactory : createUnit
    GameController *-- GameField
    GameController *-- TerrainMap
    GameController *-- Base
```

## Контракт

| Что | Правило |
|---|---|
| Урон | `max(0, (атака + бафф) − (броня + бафф + бонус клетки цели))`, считается только в `Armor::reduceDamage`. Ловушка бьёт в обход брони |
| Позиция | источник истины — сетка `GameField`; `Unit::move` private, вызывает только поле (`friend`) |
| Скорость | `max(1, floor(скорость вида × множитель текущей клетки))`; расстояние манхэттенское, проверяется только целевая клетка |
| Отказ | все проверки до изменения состояния: при отказе координаты, база и поле не меняются |
| ID | выдаётся при создании юнита, сохраняется при `clone()`: копия поля — снимок того же мира. Номер не переиспользуется, даже если юнита не поставили |
| Копия поля | юниты свои, подписчиков у копий нет — база за копией не следит |
| Flyweight | не используется: характеристики — константы в `.cpp` видов, как в ЛР1 |

Скорость видов: Swordsman 2, Tank 1, Bowman 2, Crossbowman 2, Lightcavalry 4, Heavycavalry 3.
Тяжёлые: Tank, Crossbowman, Heavycavalry.

| Клетка | Проход | Скорость | Защита |
|---|---|---|---|
| Равнина `.` | всем | ×1 | 0 |
| Лес `^` | кроме тяжёлых | ×0.5 | +10 |
| Болото `~` | всем | ×0.5 | 0 |

| Объект | Эффект (стратегия) | Повторно |
|---|---|---|
| Сундук `$` | ресурсы базе +100 | нет |
| Ловушка `x` | урон 30 | нет |
| Алтарь `A` | пехота — броня +10, лучники — атака +15, конница — атака +10 | да, бонус задаётся, не копится; действует до гибели |
| Источник `+` | лечение +40, мёртвых не лечит | да |

Объект срабатывает, когда юнит заканчивает ход на его клетке.

База: одна, в `(0, 0)`; ресурсы 200, юнит стоит 50; `health` и `defenseLevel` хранятся, но не используются.
Юнитов убирают только через `Base::removeUnit` — иначе счётчик базы разойдётся с полем.

## Паттерны

| Паттерн | Роли → классы | Зачем |
|---|---|---|
| Наблюдатель | Subject `IObservable` → `Unit`; Observer `IObserver` → `Base`; сообщение `UnitEvent` | база узнаёт о гибели в момент гибели, откуда бы ни пришёл урон; `Unit` не зависит от `Base` |
| Заместитель | Subject `Terrain`; RealSubject `Plain` / `Forest` / `Swamp`; Proxy `TerrainProxy` | общие проверки (мёртвый не ходит, множитель > 0, бонус ≥ 0) и лог в одном месте; `TerrainMap` отдаёт наружу только прокси |
| Стратегия | Strategy `IInteractionStrategy` → 5 стратегий; Context `NeutralObject` | один алтарь по-разному действует на разные категории: выбор стратегии отделён от её выполнения |

Из ЛР1 остались фабричный метод (теперь его вызывает `Base::createUnit`) и итератор (добавлен `ConstIterator`).

Журнал главного экрана: классы печатают в `std::cout` как обычно, а `OutputCapture` (RAII)
на время действия подменяет буфер потока и возвращает его в деструкторе. Классы об экране не знают.

Подвохи, которые закрывает код:
- копирующий конструктор `Unit` не копирует подписчиков;
- `notify` обходит копию списка, поэтому отписка в колбэке безопасна;
- `Destroyed` отправляется один раз, при переходе «жив → мёртв»;
- база в колбэке не удаляет юнита: мёртвых убирает `GameController` после действия;
- `~Base()` отписывается от юнитов; в `GameController` поле объявлено раньше базы, поэтому удаляется позже.

## Демонстрационные сценарии

| № | Сценарий | Что показывает |
|---|---|---|
| 1–5 | сценарии ЛР1 | фабрики, глубокое копирование, перемещение, итератор, удаление при обходе |
| 6 | база | создание через фабрики; отказы: лес для Tank, занятая клетка, клетка базы, лимит — без частично созданного юнита |
| 7 | ландшафт | равнина ×1, болото ×0.5, отказ по скорости и по проходимости — позиция не меняется; бонус леса не копится |
| 8 | объекты | алтарь для трёх категорий, сундук, ловушка, источник; повторный алтарь не усиливает |
| 9 | гибель | `Damaged` / `Destroyed`, лимит освобождается один раз, защита леса, копия поля без подписок |
| — | главный экран | спавн, ход, атака вручную; вывод классов попадает в журнал |

## Соответствие критериям оценки

| № | Требование | Вес | Где |
|---|---|---|---|
| 1 | Класс Base: создание через фабрику, учёт, характеристики | 10 | `base/Base` |
| 2 | Ландшафт: 3 типа, общий интерфейс, проход / скорость / защита | 10 | `terrain/` |
| 3 | Нейтральные объекты: 4 типа, общий интерфейс | 10 | `neutral/` |
| 4 | Три операции взаимодействия | 5 | ресурсы, урон, усиление, лечение — `neutral/strategies/` |
| 5 | Наблюдатель | 20 | `observer/`, `Unit`, `Base` |
| 6 | Заместитель | 20 | `terrain/TerrainProxy`, `TerrainMap::terrainAt` |
| 7 | Стратегия | 20 | `neutral/Altar`, `neutral/strategies/` |
| 8 | Взаимодействие юнитов | 5 | `Unit::attack`, `GameController::attack` |
