#include <algorithm> // std::count_if, std::all_of
#include <deque>     // std::deque — журнал: добавляем в конец, старое убираем из начала
#include <functional> // std::function
#include <iostream>
#include <memory> // std::make_unique, std::unique_ptr
#include <sstream> // std::istringstream — разбор чисел из введённой строки
#include <stdexcept>
#include <string>
#include <utility> // std::move
#include <vector>

#include "factories/ArcherFactory.h"
#include "factories/CavalryFactory.h"
#include "factories/InfantryFactory.h"
#include "field/GameField.h"
#include "game/GameController.h"
#include "neutral/Altar.h"
#include "neutral/EnergySource.h"
#include "neutral/Trap.h"
#include "neutral/TreasureChest.h"
#include "ui/Console.h"
#include "ui/ScenarioScreen.h"

namespace {
    // constexpr: константа, есть тип, известна при компиляции
    // namespace { } без имени: видно только внутри этого файла

    // ЛР1
    constexpr int kWidth = 6;
    constexpr int kHeight = 4;
    constexpr int kMaxUnits = 5;
    constexpr int kRainAttack = 120; // сила дождя стрел в сценариях 4 и 5

    // ЛР2: раскладка ландшафта — '.' равнина, '^' лес, '~' болото
    const std::vector<std::string> kLayout = {
        "........",
        "..^^....",
        "..^^.~~.",
        ".....~~.",
        "........",
    };
    constexpr int kBaseX = 0;
    constexpr int kBaseY = 0;

    // главный экран: поле 20x20
    const std::vector<std::string> kSandboxLayout = {
        "....................",
        "..^^^.......~~......",
        "..^^^...^...~~...^^.",
        ".......^^^.......^^.",
        "....~~..^...........",
        "....~~......^^......",
        "............^^...~~.",
        "..~~.............~~.",
        "..........^^^.......",
        "...^^.....^^^...~~~.",
        "...^^...........~~~.",
        "........~~..........",
        "........~~.....^^...",
        ".^^.............^^..",
        ".^^......^^^........",
        ".........^^^...~~...",
        "....~~.........~~...",
        "....~~....^.........",
        "..........^^^.......",
        "....................",
    };
    constexpr int kSandboxMaxUnits = 10;
    constexpr std::size_t kJournalSize = 12; // сколько последних строк журнала видно
}

/*
Сценарии ЛР1 (работают с GameField напрямую):
1. Создание поля + работы фабрики по наполнению юнитами поля
2. Глубокое копирование
3. Перемещение
4. Массовый урон всем юнитам (проверка итератора)
5. Удаление во время обхода (проверка устойчивости итератора)

Сценарии ЛР2 (через GameController):
6. База: создание юнитов через фабрики, размещение, отказы
7. Ландшафт и TerrainProxy: скорость, проходимость, позиция при отказе
8. Нейтральные объекты и Strategy: один алтарь — разные категории
9. Гибель юнита: Observer, однократное освобождение лимита, копия без подписок

Главный экран — песочница: слева карта, справа меню, снизу журнал.
Сценарии запускаются из меню на весь экран и идут по шагам (ScenarioScreen):
каждый шаг — отдельный экран, Enter — следующий шаг, q — назад в меню.
Каждый сценарий создаёт СВОЙ мир, поэтому их можно запускать
в любом порядке и сколько угодно раз
*/

// ===================== Картинки для экранов сценариев =====================
using Lines = ScenarioScreen::Lines;

void append(Lines& to, const Lines& from) {
    to.insert(to.end(), from.begin(), from.end());
}

// ЛР1: поле с подписью
Lines fieldPanel(const std::string& title, const GameField& field) {
    Lines lines = {ui::paint(title, "1")};
    append(lines, ui::fieldLines(field));
    return lines;
}

// ЛР1: подпись, счётчик и список юнитов
Lines fieldDetails(const std::string& title, const GameField& field) {
    Lines lines = {ui::paint(title, "1") + "   юнитов " + std::to_string(field.size()) + "/"
                   + std::to_string(field.maxUnits())};
    append(lines, ui::unitLines(field));
    return lines;
}

// ЛР1: поле одной строкой — для сценария перемещения
std::string fieldSummary(const std::string& name, const GameField& field) {
    return "  " + ui::padRight(name, 8) + "юнитов " + std::to_string(field.size()) + ", поле "
         + std::to_string(field.width()) + "x" + std::to_string(field.height());
}

// ЛР2: карта мира и короткая легенда / база и юниты
void setWorldView(ScenarioScreen& screen, const GameController& world) {
    screen.setView(
        [&world]() {
            Lines lines = ui::mapLines(world);
            lines.push_back("");
            append(lines, ui::shortLegendLines());
            return lines;
        },
        [&world]() {
            Lines lines = {ui::baseLine(world)};
            append(lines, ui::unitLines(world));
            return lines;
        });
}

// ===================== Подготовка ЛР1 =====================
// ставит на поле стандартную армию через три фабрики и пишет, какая фабрика кого создала
void fillArmy(GameField& field) {
    InfantryFactory infantry;
    ArcherFactory archers;
    CavalryFactory cavalry;

    // лямбда видит field по ссылке: [&field]
    auto spawn = [&field](const UnitFactory& factory, const std::string& factoryName, UnitKind kind, int x, int y) {
        bool created = field.spawnUnit(factory, kind, x, y);
        std::cout << "  " << ui::padRight(factoryName + (kind == UnitKind::Light ? " Light" : " Heavy"), 22)
                  << "-> " << (created ? field.getUnit(x, y)->getType() : "отказ")
                  << " в (" << x << ", " << y << ")\n";
    };

    spawn(infantry, "InfantryFactory", UnitKind::Light, 0, 0); // Swordsman
    spawn(infantry, "InfantryFactory", UnitKind::Heavy, 1, 0); // Tank
    spawn(archers, "ArcherFactory", UnitKind::Light, 5, 0);    // Bowman
    spawn(archers, "ArcherFactory", UnitKind::Heavy, 5, 3);    // Crossbowman
    spawn(cavalry, "CavalryFactory", UnitKind::Heavy, 2, 2);   // Heavycavalry
}

// дождь стрел: атака по каждому юниту поля с учётом его брони; возвращает, скольких задело
int arrowRain(GameField& field) {
    Attack rain(kRainAttack);
    int hits = 0;

    // проходит всех юнитов поля и наносит каждому урон
    for (Unit& unit : field) {
        int damage = rain.calculateDamage(Armor(unit.armor()));
        unit.takeDamage(damage);
        ++hits;
        std::cout << "  " << ui::padRight(unit.getType(), 13) << kRainAttack << " - " << unit.armor()
                  << " = " << damage << "  -> hp " << unit.health() << "\n";
    }
    return hits;
}

// ===================== Сценарии ЛР1 =====================
// 1. Создание поля + работы фабрики по наполнению юнитами поля
void scenCreateField() {
    ScenarioScreen screen("ЛР1 · 1. Создание поля и работа фабрик");
    GameField field(kWidth, kHeight, kMaxUnits);
    CavalryFactory cavalry;
    screen.setView([&field]() { return fieldPanel("ПОЛЕ 6x4", field); },
                   [&field]() { return fieldDetails("ЮНИТЫ", field); });

    screen.addStep("Пустое поле",
        "GameField(6, 4, 5) создаёт поле 6x4 с лимитом 5 юнитов. Все клетки пустые.",
        [&field]() {
            std::cout << ui::check(field.size() == 0, "юнитов 0, лимит " + std::to_string(field.maxUnits())) << "\n";
        });
    screen.addStep("Армия через фабрики",
        "Поле не знает конкретных классов юнитов: юнита создаёт фабрика (Фабричный метод), "
        "а поле только ставит его в клетку.",
        [&field]() {
            fillArmy(field);
            std::cout << ui::check(field.size() == kMaxUnits, "на поле 5 юнитов из трёх фабрик") << "\n";
        });
    screen.addStep("Занятая клетка и лимит",
        "При ошибке spawnUnit возвращает false и не меняет поле: в занятую клетку и сверх лимита "
        "юнит не создаётся.",
        [&field, &cavalry]() {
            bool busy = field.spawnUnit(cavalry, UnitKind::Light, 0, 0);
            std::cout << "  spawnUnit в занятую клетку (0, 0)  -> " << std::boolalpha << busy << "\n";
            bool overLimit = field.spawnUnit(cavalry, UnitKind::Light, 3, 3);
            std::cout << "  spawnUnit в (3, 3) при 5 из 5      -> " << overLimit << "\n";
            std::cout << ui::check(!busy && !overLimit && field.size() == kMaxUnits, "юнитов по-прежнему 5") << "\n";
        });
    screen.addStep("Координаты вне поля",
        "Клетки (10, 10) не существует — это ошибка вызывающего кода, поэтому поле бросает "
        "out_of_range, а не возвращает false.",
        [&field, &cavalry]() {
            bool thrown = false;
            try {
                field.spawnUnit(cavalry, UnitKind::Light, 10, 10);
            } catch (const std::out_of_range& e) {
                thrown = true;
                std::cout << "  out_of_range: " << e.what() << "\n";
            }
            std::cout << ui::check(thrown, "spawnUnit(..., 10, 10) бросил исключение") << "\n";
        });
    screen.addStep("Ход Heavycavalry",
        "moveUnit переносит юнита в другую клетку: объект тот же, меняются только клетка и координаты.",
        [&field]() {
            const Unit* before = field.getUnit(2, 2);
            bool moved = field.moveUnit(2, 2, 3, 1);
            std::cout << "  moveUnit (2, 2) -> (3, 1)  -> " << std::boolalpha << moved << "\n";
            std::cout << ui::check(moved && field.getUnit(2, 2) == nullptr && field.getUnit(3, 1) == before,
                                   "клетка (2, 2) пуста, в (3, 1) тот же объект") << "\n";
        });
    screen.run();
}

// 2. Глубокое копирование
void scenCopy() {
    ScenarioScreen screen("ЛР1 · 2. Глубокое копирование");
    GameField original(kWidth, kHeight, kMaxUnits);
    std::unique_ptr<GameField> copy; // появится на шаге 2
    screen.setView(
        [&original, &copy]() {
            Lines notYet = {ui::paint("КОПИЯ", "1"), "", ui::paint("  ещё не создана", "90")};
            return ui::sideBySide(fieldPanel("ОРИГИНАЛ", original), copy ? fieldPanel("КОПИЯ", *copy) : notYet, 4);
        },
        [&original, &copy]() {
            Lines lines = fieldDetails("ОРИГИНАЛ", original);
            if (copy) {
                append(lines, fieldDetails("КОПИЯ", *copy));
            }
            return lines;
        });

    screen.addStep("Армия в оригинале",
        "Собираем исходное поле, которое дальше будем копировать.",
        [&original]() { fillArmy(original); });
    screen.addStep("GameField copy(original)",
        "Конструктор копирования вызывает clone() у каждого юнита (Прототип): у копии СВОИ объекты "
        "юнитов, а не указатели на юнитов оригинала.",
        [&original, &copy]() {
            copy = std::make_unique<GameField>(original);
            const Unit* inOriginal = original.getUnit(1, 0);
            const Unit* inCopy = copy->getUnit(1, 0);
            std::cout << "  Tank (1, 0): в оригинале " << inOriginal << ", в копии " << inCopy << "\n";
            std::cout << ui::check(inOriginal != inCopy, "адреса разные — это два разных объекта") << "\n";
            std::cout << ui::check(inOriginal->id() == inCopy->id(), "ID одинаковые — копия это снимок того же мира") << "\n";
        });
    screen.addStep("Меняем только копию",
        "Всем юнитам копии -40 hp, Swordsman из копии удалён. Оригинал не должен измениться — "
        "иначе копирование было бы поверхностным.",
        [&original, &copy]() {
            for (Unit& unit : *copy) {
                unit.takeDamage(40);
            }
            copy->removeUnit(0, 0);
            std::cout << "  в копии: всем -40 hp, Swordsman (0, 0) удалён\n";
            std::cout << ui::check(copy->size() == 4, "в копии 4 юнита") << "\n";
            std::cout << ui::check(original.size() == kMaxUnits && original.getUnit(1, 0)->health() == 200,
                                   "в оригинале 5 юнитов, у Tank 200 hp — не пострадал") << "\n";
        });
    screen.addStep("Присваивание копированием",
        "assigned = original: operator= копирует во временный объект и забирает его перемещением. "
        "Старое содержимое assigned удаляется само.",
        [&original]() {
            GameField assigned(2, 2, 1);
            std::cout << "  до:    " << fieldSummary("assigned", assigned) << "\n";
            assigned = original;
            std::cout << "  после: " << fieldSummary("assigned", assigned) << "\n";
            std::cout << ui::check(assigned.size() == kMaxUnits && assigned.width() == kWidth,
                                   "в assigned 5 юнитов и поле 6x4, как в оригинале") << "\n";
        });
    screen.run();
}

// 3. Перемещение
void scenMove() {
    ScenarioScreen screen("ЛР1 · 3. Перемещение поля");
    GameField source(kWidth, kHeight, kMaxUnits);
    std::unique_ptr<GameField> moved; // появится на шаге 2
    GameField target(3, 3, 3);
    const Unit* tank = nullptr; // адрес Tank до перемещения
    screen.setView(
        // слева — то поле, у которого сейчас армия
        [&source, &moved, &target]() {
            if (target.size() > 0) {
                return fieldPanel("target", target);
            }
            if (moved && moved->size() > 0) {
                return fieldPanel("moved", *moved);
            }
            return fieldPanel("source", source);
        },
        [&source, &moved, &target]() {
            Lines lines = {ui::paint("ПОЛЯ", "1"), fieldSummary("source", source)};
            lines.push_back(moved ? fieldSummary("moved", *moved) : ui::paint("  moved   ещё не создано", "90"));
            lines.push_back(fieldSummary("target", target));
            return lines;
        });

    screen.addStep("Армия в source",
        "Собираем поле и запоминаем адрес Tank, чтобы потом сравнить.",
        [&source, &tank]() {
            fillArmy(source);
            tank = source.getUnit(1, 0);
            std::cout << "  адрес Tank (1, 0): " << tank << "\n";
        });
    screen.addStep("GameField moved(std::move(source))",
        "Конструктор перемещения не копирует юнитов, а забирает их целиком. Адреса юнитов не меняются, "
        "а source остаётся пустым полем 0x0 — его можно безопасно удалить.",
        [&source, &moved, &tank]() {
            moved = std::make_unique<GameField>(std::move(source));
            std::cout << "  адрес Tank в moved: " << moved->getUnit(1, 0) << "\n";
            std::cout << ui::check(moved->getUnit(1, 0) == tank, "Tank — тот же объект, адрес не изменился") << "\n";
            std::cout << ui::check(source.size() == 0 && source.width() == 0, "source пуст: 0 юнитов, 0x0") << "\n";
        });
    screen.addStep("target = std::move(moved)",
        "Присваивание перемещением: старые клетки target (3x3) удаляются, target забирает юнитов moved.",
        [&moved, &target, &tank]() {
            target = std::move(*moved);
            std::cout << ui::check(target.size() == kMaxUnits && target.getUnit(1, 0) == tank,
                                   "в target 5 юнитов, Tank — всё тот же объект") << "\n";
            std::cout << ui::check(moved->size() == 0, "moved пуст") << "\n";
        });
    screen.run();
}

// 4. Массовый урон всем юнитам (проверка итератора)
void scenIterate() {
    ScenarioScreen screen("ЛР1 · 4. Обход итератором");
    GameField field(kWidth, kHeight, kMaxUnits);
    screen.setView([&field]() { return fieldPanel("ПОЛЕ 6x4", field); },
                   [&field]() { return fieldDetails("ЮНИТЫ", field); });

    screen.addStep("Армия", "Собираем поле для обхода.", [&field]() { fillArmy(field); });
    screen.addStep("Дождь стрел",
        "range-for по полю идёт через Iterator: пустые клетки он пропускает, каждый юнит получает "
        "урон " + std::to_string(kRainAttack) + " - броня.",
        [&field]() {
            int hits = arrowRain(field);
            std::cout << ui::check(hits == field.size(), "итератор прошёл всех " + std::to_string(hits)
                                   + " юнитов, пустые клетки пропущены") << "\n";
        });
    screen.addStep("std::count_if по полю",
        "Итератор совместим с алгоритмами STL: std::count_if считает живых, не зная, как устроено поле.",
        [&field]() {
            auto alive = std::count_if(field.begin(), field.end(), [](const Unit& unit) { return unit.isAlive(); });
            std::cout << "  std::count_if(field.begin(), field.end(), isAlive) = " << alive << "\n";
            std::cout << ui::check(alive == 2, "живы 2 из 5: Tank и Heavycavalry") << "\n";
        });
    screen.run();
}

// 5. Удаление во время обхода (проверка устойчивости итератора)
void scenRemoveWhileIterating() {
    ScenarioScreen screen("ЛР1 · 5. Удаление погибших во время обхода");
    GameField field(kWidth, kHeight, kMaxUnits);
    screen.setView([&field]() { return fieldPanel("ПОЛЕ 6x4", field); },
                   [&field]() { return fieldDetails("ЮНИТЫ", field); });

    screen.addStep("Армия", "Собираем поле.", [&field]() { fillArmy(field); });
    screen.addStep("Дождь стрел", "Сначала кого-то убиваем, иначе удалять будет некого.",
        [&field]() { arrowRain(field); });
    screen.addStep("Удаляем погибших при обходе",
        "Сначала сдвигаем итератор (it++ возвращает старую позицию), потом удаляем юнита по старой "
        "позиции. Итератор не смотрит на удалённого юнита, а removeUnit не меняет размер вектора клеток.",
        [&field]() {
            // проходит всех юнитов поля и удаляет мёртвых
            for (auto it = field.begin(); it != field.end();) {
                auto current = it++;
                if (!current->isAlive()) {
                    std::cout << "  убираем " << current->getType() << " из ("
                              << current->x() << ", " << current->y() << ")\n";
                    field.removeUnit(current->x(), current->y());
                }
            }
            bool allAlive = std::all_of(field.begin(), field.end(), [](const Unit& unit) { return unit.isAlive(); });
            std::cout << ui::check(field.size() == 2 && allAlive, "осталось 2 юнита, все живы") << "\n";
        });
    screen.run();
}

// ===================== Сценарии ЛР2 =====================
// 6. База: создание юнитов через прежние фабрики, размещение, отказы
void scenBase() {
    ScenarioScreen screen("ЛР2 · 6. База: создание юнитов через фабрики");
    InfantryFactory infantry;
    ArcherFactory archers;
    CavalryFactory cavalry;
    // база в (0,0), лимит 4 юнита; ресурсов 200, юнит стоит 50
    GameController world(kLayout, kBaseX, kBaseY, 4);
    const Base& base = world.base();
    setWorldView(screen, world);

    screen.addStep("Swordsman на равнину",
        "База создаёт юнита через прежнюю фабрику: проверяет лимит и ресурсы, спрашивает клетку через "
        "TerrainProxy, ставит юнита на поле и подписывается на его события. Юнит стоит 50.",
        [&]() {
            bool ok = world.spawnUnit(infantry, UnitKind::Light, 1, 0);
            std::cout << ui::check(ok && base.unitCount() == 1 && base.resources() == 150,
                                   "юнит создан, ресурсы 200 -> 150") << "\n";
        });
    screen.addStep("Tank в лес — отказ",
        "Прокси передаёт вопрос клетке «Лес», она не пускает тяжёлых. База отказывает ДО оплаты: "
        "ресурсы и счётчик не меняются.",
        [&]() {
            bool ok = world.spawnUnit(infantry, UnitKind::Heavy, 2, 1);
            std::cout << ui::check(!ok && base.unitCount() == 1 && base.resources() == 150,
                                   "юнит не создан, ресурсы по-прежнему 150") << "\n";
        });
    screen.addStep("Tank на равнину, Bowman в лес",
        "В тот же лес лёгкому лучнику можно: ответ зависит и от клетки, и от юнита.",
        [&]() {
            bool tank = world.spawnUnit(infantry, UnitKind::Heavy, 1, 1);
            bool bowman = world.spawnUnit(archers, UnitKind::Light, 3, 1);
            std::cout << ui::check(tank && bowman && base.unitCount() == 3, "оба созданы, юнитов 3") << "\n";
        });
    screen.addStep("Занятая клетка и клетка базы",
        "Отказ не оставляет «половины» юнита: если клетка занята юнитом или самой базой, ничего не "
        "создано и не оплачено.",
        [&]() {
            bool busy = world.spawnUnit(cavalry, UnitKind::Light, 1, 0);
            bool onBase = world.spawnUnit(cavalry, UnitKind::Light, kBaseX, kBaseY);
            std::cout << ui::check(!busy && !onBase && base.unitCount() == 3 && base.resources() == 50,
                                   "юнитов 3, ресурсы 50 — как до попыток") << "\n";
        });
    screen.addStep("Лимит 4 юнита",
        "Четвёртый юнит создаётся, пятый — нет: за лимитом следит база.",
        [&]() {
            bool fourth = world.spawnUnit(cavalry, UnitKind::Light, 5, 0);
            bool fifth = world.spawnUnit(cavalry, UnitKind::Heavy, 6, 0);
            std::cout << ui::check(fourth && !fifth && base.unitCount() == 4, "юнитов 4 из 4, пятый не создан") << "\n";
        });
    screen.run();
}

// 7. Ландшафт и TerrainProxy: скорость, проходимость, позиция при отказе
void scenTerrain() {
    ScenarioScreen screen("ЛР2 · 7. Ландшафт и TerrainProxy");
    InfantryFactory infantry;
    CavalryFactory cavalry;
    GameController world(kLayout, kBaseX, kBaseY, 4);
    setWorldView(screen, world);

    screen.addStep("Три юнита на равнине",
        "Lightcavalry (скорость 4), Tank (1) и Swordsman (2). Дальше смотрим, как клетка меняет ход.",
        [&]() {
            world.spawnUnit(cavalry, UnitKind::Light, 1, 3);  // Lightcavalry
            world.spawnUnit(infantry, UnitKind::Heavy, 1, 2); // Tank
            world.spawnUnit(infantry, UnitKind::Light, 1, 1); // Swordsman
            std::cout << ui::check(world.base().unitCount() == 3, "юнитов 3") << "\n";
        });
    screen.addStep("Lightcavalry в болото",
        "Скорость считается по клетке, ОТКУДА идём: равнина x1, значит 4 клетки. До (5, 3) ровно 4.",
        [&]() {
            bool ok = world.moveUnit(1, 3, 5, 3);
            std::cout << ui::check(ok && world.unitAt(5, 3) != nullptr, "Lightcavalry в (5, 3), в болоте") << "\n";
        });
    screen.addStep("Из болота — вдвое медленнее",
        "В болоте x0.5: 4 -> 2 клетки, а до (5, 0) нужно 3. Ход отклонён ДО изменения поля, "
        "юнит остаётся на месте.",
        [&]() {
            bool ok = world.moveUnit(5, 3, 5, 0);
            std::cout << ui::check(!ok && world.unitAt(5, 3) != nullptr, "отказ, Lightcavalry осталась в (5, 3)") << "\n";
        });
    screen.addStep("Tank в лес — отказ",
        "Прокси передаёт вопрос клетке «Лес», она не пускает тяжёлых.",
        [&]() {
            bool ok = world.moveUnit(1, 2, 2, 2);
            std::cout << ui::check(!ok && world.unitAt(1, 2) != nullptr, "отказ, Tank остался в (1, 2)") << "\n";
        });
    screen.addStep("Swordsman в лес",
        "Лёгкому пехотинцу в лес можно.",
        [&]() {
            bool ok = world.moveUnit(1, 1, 2, 1);
            std::cout << ui::check(ok && world.unitAt(2, 1) != nullptr, "Swordsman в (2, 1), в лесу") << "\n";
        });
    screen.addStep("Бонус леса читаем дважды",
        "defenseBonus — чистый расчёт: прокси передаёт вопрос клетке и ничего не запоминает, "
        "поэтому значение не накапливается.",
        [&]() {
            const Unit& swordsman = *world.unitAt(2, 1);
            int first = world.map().terrainAt(2, 1).defenseBonus(swordsman);
            int second = world.map().terrainAt(2, 1).defenseBonus(swordsman);
            std::cout << ui::check(first == 10 && second == 10, "оба раза +10") << "\n";
        });
    screen.run();
}

// 8. Нейтральные объекты и Strategy
void scenObjects() {
    ScenarioScreen screen("ЛР2 · 8. Нейтральные объекты и Strategy");
    InfantryFactory infantry;
    ArcherFactory archers;
    CavalryFactory cavalry;
    GameController world(kLayout, kBaseX, kBaseY, 4);
    const Base& base = world.base();
    setWorldView(screen, world);

    screen.addStep("Объекты и три юнита",
        "Алтарь, сундук, ловушка и источник — нейтральные объекты. Каждый действует на юнита через "
        "свою стратегию (Strategy).",
        [&]() {
            world.placeObject(3, 0, std::make_unique<Altar>());
            world.placeObject(5, 0, std::make_unique<TreasureChest>());
            world.placeObject(3, 4, std::make_unique<Trap>());
            world.placeObject(4, 4, std::make_unique<EnergySource>());
            std::cout << "  алтарь (3, 0), сундук (5, 0), ловушка (3, 4), источник (4, 4)\n";
            world.spawnUnit(archers, UnitKind::Light, 2, 0);  // Bowman
            world.spawnUnit(infantry, UnitKind::Light, 1, 0); // Swordsman
            world.spawnUnit(cavalry, UnitKind::Light, 1, 1);  // Lightcavalry
            std::cout << ui::check(base.unitCount() == 3, "юнитов 3") << "\n";
        });
    screen.addStep("Bowman на алтарь",
        "Алтарь выбирает стратегию по категории юнита: лучнику — AttackBoost +15.",
        [&]() {
            world.moveUnit(2, 0, 3, 0);
            std::cout << ui::check(world.unitAt(3, 0)->attackBonus() == 15, "атака Bowman 30 + 15") << "\n";
        });
    screen.addStep("Bowman на сундук",
        "Сундук работает через ResourceStrategy: +100 ресурсов базе, и сундук пустеет.",
        [&]() {
            int before = base.resources();
            world.moveUnit(3, 0, 5, 0);
            std::cout << ui::check(base.resources() == before + 100, "ресурсы базы " + std::to_string(before)
                                   + " -> " + std::to_string(base.resources())) << "\n";
        });
    screen.addStep("Ещё раз: алтарь и сундук",
        "Бонус алтаря задаётся, а не прибавляется — снова +15, а не +30. Пустой сундук больше ничего не даёт.",
        [&]() {
            world.moveUnit(5, 0, 3, 0);
            int before = base.resources();
            world.moveUnit(3, 0, 5, 0);
            std::cout << ui::check(world.unitAt(5, 0)->attackBonus() == 15, "бонус атаки по-прежнему +15") << "\n";
            std::cout << ui::check(base.resources() == before, "ресурсы не изменились") << "\n";
        });
    screen.addStep("Swordsman на алтарь и в лес",
        "Тот же объект Altar, но пехоте он даёт ArmorBoost +10 к броне — другая стратегия для другой категории.",
        [&]() {
            world.moveUnit(1, 0, 3, 0);
            world.moveUnit(3, 0, 3, 1);
            std::cout << ui::check(world.unitAt(3, 1)->armorBonus() == 10, "броня Swordsman 5 + 10") << "\n";
        });
    screen.addStep("Lightcavalry на алтарь",
        "Коннице алтарь даёт AttackBoost +10.",
        [&]() {
            world.moveUnit(1, 1, 3, 0);
            std::cout << ui::check(world.unitAt(3, 0)->attackBonus() == 10, "атака Lightcavalry 20 + 10") << "\n";
        });
    screen.addStep("Ловушка, источник, ловушка",
        "Ловушка — DamageStrategy (-30 hp в обход брони), срабатывает один раз. Источник — HealStrategy "
        "(+40, но не выше максимума), работает всегда.",
        [&]() {
            world.moveUnit(3, 0, 3, 4);
            int afterTrap = world.unitAt(3, 4)->health();
            world.moveUnit(3, 4, 4, 4);
            int afterSource = world.unitAt(4, 4)->health();
            world.moveUnit(4, 4, 3, 4);
            int afterSecondTrap = world.unitAt(3, 4)->health();
            std::cout << ui::check(afterTrap == 170, "после ловушки hp 200 -> 170") << "\n";
            std::cout << ui::check(afterSource == 200, "после источника hp 200 — не выше максимума") << "\n";
            std::cout << ui::check(afterSecondTrap == 200, "ловушка второй раз не сработала") << "\n";
        });
    screen.run();
}

// 9. Гибель юнита: Observer, однократное освобождение лимита, копия без подписок
void scenDeath() {
    ScenarioScreen screen("ЛР2 · 9. Гибель юнита: Observer");
    InfantryFactory infantry;
    ArcherFactory archers;
    GameController world(kLayout, kBaseX, kBaseY, 2);
    const Base& base = world.base();
    setWorldView(screen, world);

    screen.addStep("Два юнита при лимите 2",
        "База подписывается на каждого созданного юнита и получает событие Created. Третий юнит в лимит не влезает.",
        [&]() {
            world.spawnUnit(archers, UnitKind::Heavy, 1, 0);  // Crossbowman: атака 50
            world.spawnUnit(infantry, UnitKind::Light, 2, 0); // Swordsman: hp 100, броня 5
            bool third = world.spawnUnit(infantry, UnitKind::Light, 1, 1);
            std::cout << ui::check(!third && base.unitCount() == 2, "юнитов 2 из 2, третий не создан") << "\n";
        });
    screen.addStep("Crossbowman бьёт Swordsman трижды",
        "Урон 50 - 5 = 45, каждый удар — событие Damaged. На третьем ударе hp 0: юнит шлёт Destroyed "
        "ровно один раз, база освобождает место, контроллер убирает погибшего ПОСЛЕ удара.",
        [&]() {
            for (int i = 0; i < 3; ++i) {
                world.attack(1, 0, 2, 0);
            }
            std::cout << ui::check(base.unitCount() == 1 && world.unitAt(2, 0) == nullptr,
                                   "юнитов 1 из 2, клетка (2, 0) пуста") << "\n";
        });
    screen.addStep("Новый Swordsman в лес",
        "Место освободилось ровно один раз: одного нового юнита создать можно.",
        [&]() {
            bool ok = world.spawnUnit(infantry, UnitKind::Light, 2, 1);
            std::cout << ui::check(ok && base.unitCount() == 2, "юнит создан, юнитов снова 2 из 2") << "\n";
        });
    screen.addStep("Удар по юниту в лесу",
        "Прокси отдаёт бонус защиты леса +10: урон 50 - (5 + 10) = 35.",
        [&]() {
            world.attack(1, 0, 2, 1);
            std::cout << ui::check(world.unitAt(2, 1)->health() == 65, "hp Swordsman 100 -> 65") << "\n";
        });
    screen.addStep("Копия поля без подписок",
        "Копия юнита не получает подписчиков: урон в копии до базы не доходит — в логе нет строки [База].",
        [&]() {
            GameField copy(world.field());
            Unit* copied = copy.getUnit(2, 1);
            copied->takeDamage(30);
            std::cout << "  в копии Swordsman получил 30 урона\n";
            std::cout << ui::check(copied->health() == 35 && world.unitAt(2, 1)->health() == 65,
                                   "в копии hp 35, в мире hp 65") << "\n";
        });
    screen.run();
}

// ===================== Ввод =====================
// читает строку целиком: так в потоке не остаётся лишних '\n', и Enter работает предсказуемо
// false — ввод закончился (EOF)
bool readLine(const std::string& prompt, std::string& line) {
    std::cout << prompt;
    return static_cast<bool>(std::getline(std::cin, line));
}

// достаёт из строки ровно count целых чисел; false — чисел меньше или есть мусор
bool parseInts(const std::string& line, std::vector<int>& values, std::size_t count) {
    std::istringstream input(line);
    values.clear();
    int value = 0;
    while (input >> value) {
        values.push_back(value);
    }
    // !input.eof(): разбор остановился не в конце строки — значит, встретилось не число
    return values.size() == count && input.eof();
}

// ===================== Сценарии на весь экран =====================
// каждый сценарий сам показывает свои шаги и ждёт Enter
void runScenario(int number) {
    switch (number) {
        case 1: scenCreateField(); break;
        case 2: scenCopy(); break;
        case 3: scenMove(); break;
        case 4: scenIterate(); break;
        case 5: scenRemoveWhileIterating(); break;
        case 6: scenBase(); break;
        case 7: scenTerrain(); break;
        case 8: scenObjects(); break;
        case 9: scenDeath(); break;
        default: break; // номер уже проверен в main
    }
}

// ===================== Главный экран =====================
// мир песочницы; unique_ptr — чтобы пересоздать мир командой «новый мир»
// (GameController нельзя копировать и перемещать: база держит ссылки на его поля)
std::unique_ptr<GameController> makeSandboxWorld() {
    auto world = std::make_unique<GameController>(kSandboxLayout, kBaseX, kBaseY, kSandboxMaxUnits);
    world->placeObject(6, 1, std::make_unique<Altar>());
    world->placeObject(13, 16, std::make_unique<Altar>());
    world->placeObject(14, 0, std::make_unique<TreasureChest>());
    world->placeObject(18, 18, std::make_unique<TreasureChest>());
    world->placeObject(9, 6, std::make_unique<Trap>());
    world->placeObject(7, 10, std::make_unique<Trap>());
    world->placeObject(2, 4, std::make_unique<EnergySource>());
    world->placeObject(17, 4, std::make_unique<EnergySource>());
    return world;
}

// журнал: последние kJournalSize строк вывода
void addToJournal(std::deque<std::string>& journal, const std::vector<std::string>& lines) {
    for (const std::string& line : lines) {
        journal.push_back(line);
    }
    while (journal.size() > kJournalSize) {
        journal.pop_front();
    }
}

// выполнить действие и всё, что оно напечатает, отправить в журнал
// std::function<void()> — «любое действие без параметров»; сюда передаём лямбды
void runAction(const std::string& title, const std::function<void()>& action,
               std::deque<std::string>& journal) {
    std::vector<std::string> lines;
    {
        // пока capture жив, std::cout пишет в буфер; на выходе из блока поток вернётся на место
        OutputCapture capture;
        try {
            action();
        } catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << "\n";
        }
        lines = capture.lines();
    }
    lines.insert(lines.begin(), "> " + title);
    addToJournal(journal, lines);
}

std::vector<std::string> menuLines(const GameController& world) {
    std::vector<std::string> lines = {
        ui::paint("МЕНЮ", "1"),
        " 1  создать юнита",
        " 2  ход",
        " 3  атака",
        " 4  список юнитов",
        " 5  новый мир",
        "",
        ui::paint("СЦЕНАРИИ НА ВЕСЬ ЭКРАН", "1"),
        " 6  сценарии ЛР1 (1–5)",
        " 7  сценарии ЛР2 (6–9)",
        "",
        " 0  выход",
        "",
        ui::paint("БАЗА", "1"),
        " юнитов " + std::to_string(world.base().unitCount()) + "/" + std::to_string(world.base().maxUnits())
            + "   ресурсы " + std::to_string(world.base().resources()),
        "",
    };
    for (const std::string& line : ui::legendLines()) {
        lines.push_back(line);
    }
    return lines;
}

// правая колонка при выборе 6 / 7: список сценариев вместо меню
std::vector<std::string> scenarioLines(bool firstLab) {
    if (firstLab) {
        return {
            ui::paint("СЦЕНАРИИ ЛР1", "1"),
            " 1  создание поля + фабрики",
            " 2  глубокое копирование",
            " 3  перемещение поля",
            " 4  обход итератором",
            " 5  удаление во время обхода",
            "",
            ui::paint(" номер + Enter — запустить", "90"),
            ui::paint(" пустой Enter — назад", "90"),
        };
    }
    return {
        ui::paint("СЦЕНАРИИ ЛР2", "1"),
        " 6  база: создание юнитов",
        " 7  ландшафт и Proxy",
        " 8  нейтральные объекты и Strategy",
        " 9  гибель юнита и Observer",
        "",
        ui::paint(" номер + Enter — запустить", "90"),
        ui::paint(" пустой Enter — назад", "90"),
    };
}

// вид юнита 1–6 -> фабрика и лёгкий/тяжёлый
// 1–2 пехота, 3–4 лучники, 5–6 конница; нечётный — лёгкий, чётный — тяжёлый
const UnitFactory& factoryFor(int kind, const UnitFactory& infantry,
                              const UnitFactory& archers, const UnitFactory& cavalry) {
    if (kind <= 2) {
        return infantry;
    }
    if (kind <= 4) {
        return archers;
    }
    return cavalry;
}

// ===================== main =====================
int main() {
    InfantryFactory infantry;
    ArcherFactory archers;
    CavalryFactory cavalry;

    std::unique_ptr<GameController> world = makeSandboxWorld();
    std::deque<std::string> journal = {"Песочница: создавайте юнитов и ходите ими. Сценарии — пункты 6 и 7."};

    while (true) {
        ui::drawScreen(ui::mapLines(*world), menuLines(*world),
                       std::vector<std::string>(journal.begin(), journal.end()));

        std::string line;
        if (!readLine("\nКоманда: ", line)) {
            return 0;
        }
        std::vector<int> values;
        if (!parseInts(line, values, 1)) {
            addToJournal(journal, {"Нужно ввести номер команды"});
            continue;
        }

        switch (values[0]) {
            case 0: {
                return 0;
            }
            case 1: {
                if (!readLine("Вид (1 Swordsman, 2 Tank, 3 Bowman, 4 Crossbowman, 5 Lightcavalry, 6 Heavycavalry) и x y: ", line)) {
                    return 0;
                }
                if (!parseInts(line, values, 3) || values[0] < 1 || values[0] > 6) {
                    addToJournal(journal, {"Неверный ввод: нужно «вид x y», вид от 1 до 6"});
                    break;
                }
                const UnitFactory& factory = factoryFor(values[0], infantry, archers, cavalry);
                UnitKind kind = (values[0] % 2 == 1) ? UnitKind::Light : UnitKind::Heavy;
                int x = values[1];
                int y = values[2];
                // [&] — лямбда видит переменные вокруг по ссылке
                runAction("создать юнита в (" + std::to_string(x) + ", " + std::to_string(y) + ")",
                          [&]() { world->spawnUnit(factory, kind, x, y); }, journal);
                break;
            }
            case 2: {
                if (!readLine("Откуда x y и куда x y: ", line)) {
                    return 0;
                }
                if (!parseInts(line, values, 4)) {
                    addToJournal(journal, {"Неверный ввод: нужно «x y x y»"});
                    break;
                }
                runAction("ход (" + std::to_string(values[0]) + ", " + std::to_string(values[1]) + ") -> ("
                              + std::to_string(values[2]) + ", " + std::to_string(values[3]) + ")",
                          [&]() { world->moveUnit(values[0], values[1], values[2], values[3]); }, journal);
                break;
            }
            case 3: {
                if (!readLine("Кто x y и кого x y: ", line)) {
                    return 0;
                }
                if (!parseInts(line, values, 4)) {
                    addToJournal(journal, {"Неверный ввод: нужно «x y x y»"});
                    break;
                }
                runAction("атака (" + std::to_string(values[0]) + ", " + std::to_string(values[1]) + ") -> ("
                              + std::to_string(values[2]) + ", " + std::to_string(values[3]) + ")",
                          [&]() { world->attack(values[0], values[1], values[2], values[3]); }, journal);
                break;
            }
            case 4: {
                std::vector<std::string> lines = ui::unitLines(*world);
                lines.insert(lines.begin(), "> список юнитов");
                addToJournal(journal, lines);
                break;
            }
            case 5: {
                world = makeSandboxWorld(); // старый мир удалится сам: unique_ptr
                journal.clear();
                addToJournal(journal, {"> новый мир"});
                break;
            }
            case 6:
            case 7: {
                bool firstLab = values[0] == 6;
                int low = firstLab ? 1 : 6;
                int high = firstLab ? 5 : 9;
                // та же карта и журнал, но справа — список сценариев
                ui::drawScreen(ui::mapLines(*world), scenarioLines(firstLab),
                               std::vector<std::string>(journal.begin(), journal.end()));
                if (!readLine("\nНомер сценария (" + std::to_string(low) + "–" + std::to_string(high)
                                  + "), пустой Enter — назад: ", line)) {
                    return 0;
                }
                if (line.empty()) {
                    break;
                }
                if (!parseInts(line, values, 1) || values[0] < low || values[0] > high) {
                    addToJournal(journal, {"Нет такого сценария: " + line});
                    break;
                }
                runScenario(values[0]);
                break;
            }
            default: {
                addToJournal(journal, {"Нет команды " + line});
                break;
            }
        }
    }
}
