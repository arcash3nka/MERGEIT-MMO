#include <algorithm> // std::count_if, std::all_of, std::any_of
#include <cstdint>   // std::uint32_t — контрольная сумма снимка
#include <cstdio>    // std::remove — удалить файл журнала / сохранения перед сценарием
#include <deque>     // std::deque — журнал: добавляем в конец, старое убираем из начала
#include <fstream>   // std::ifstream / std::fstream — файл журнала (ЛР4) и сохранения (ЛР5)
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
#include "game/GameFacade.h"
#include "game/GameMediator.h"
#include "logging/ConsoleLogger.h"
#include "logging/LogFactory.h"
#include "neutral/Altar.h"
#include "neutral/EnergySource.h"
#include "neutral/NeutralObject.h"
#include "neutral/Trap.h"
#include "neutral/TreasureChest.h"
#include "save/FileValidator.h"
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
    constexpr std::size_t kJournalSize = 16; // сколько последних строк журнала видно

    // ЛР3: карта сценариев 10–14 — побольше, чтобы было где строить
    const std::vector<std::string> kLab3Layout = {
        "..........",
        "..^^......",
        "..^^..~~..",
        "......~~..",
        "..........",
        "......^...",
        "..........",
        "..........",
    };
    constexpr int kLab3MaxUnits = 6;
    constexpr int kMissingId = 100000; // заведомо несуществующий ID для проверок отказа
}

/*
Сценарии ЛР1 (работают с GameField напрямую):
1. Создание поля + работы фабрики по наполнению юнитами поля
2. Глубокое копирование
3. Перемещение
4. Массовый урон всем юнитам (проверка итератора)
5. Удаление во время обхода (проверка устойчивости итератора)

Сценарии ЛР2 (через GameMediator):
6. База: создание юнитов через фабрики, размещение, отказы
7. Ландшафт и TerrainProxy: скорость, проходимость, позиция при отказе
8. Нейтральные объекты и Strategy: один алтарь — разные категории
9. Гибель юнита: Observer, однократное освобождение лимита, копия без подписок

Сценарии ЛР3 (текстовые команды через GameFacade::processInput):
10. create и stats: Command + Chain of Responsibility + Facade
11. Ход и атака по реальным ID: прежний ландшафт и одна формула урона, лечение
12. Здания, исследование, производство: координация в GameMediator
13. Сбор ресурсов и распределение: повтор события, единый учёт ресурсов
14. Ошибки ввода и отказы без побочных изменений

Сценарии ЛР4 (журнал: LoggingProxy + форматтеры + логгеры):
15. Журнал в консоль, текстовый формат: ход и атака
16. Журнал в файл, формат JSON; закрытие файла при смене логгера (RAII)
17. Гибель юнита (ALERT), отключение журнала (null) и повторное включение
18. Смена формата на лету: CSV -> текст

Сценарии ЛР5 (сохранение и загрузка: Memento + RAII + валидация файла):
19. Сохранение текущего состояния: save game1.sav
20. Загрузка в другой мир: load game1.sav, stats units — всё совпадает
21. Загрузка повреждённого файла: ошибка проверки, мир не изменён
22. save mid.sav, attack, load mid.sav — продолжение без перезапуска, подписки один раз

Главный экран — игра (ЛР3–ЛР5): слева карта, справа база и подсказка, снизу журнал.
Игрок вводит текстовые команды; они идут в GameFacade::processInput.
Служебные слова программы (не игры): scenarios, new, quit.
Сценарии запускаются на весь экран и идут по шагам (ScenarioScreen):
каждый шаг — отдельный экран, Enter — следующий шаг, q — назад в игру.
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
void setWorldView(ScenarioScreen& screen, const GameMediator& world) {
    screen.setView(
        [&world]() {
            Lines lines = ui::mapLines(world);
            lines.push_back("");
            append(lines, ui::shortLegendLines());
            return lines;
        },
        [&world]() {
            Lines lines = {ui::baseLine(world)};
            append(lines, ui::buildingLines(world)); // ЛР3; в сценариях ЛР2 зданий нет — строк не будет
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
    // ЛР4: журнал сценария — в консоль, текстом; объявлен ДО мира, значит, переживёт его
    ConsoleLogger console(createFormatter("text"));
    GameMediator world(kLayout, kBaseX, kBaseY, 4, console);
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
    // ЛР4: журнал сценария — в консоль, текстом; объявлен ДО мира, значит, переживёт его
    ConsoleLogger console(createFormatter("text"));
    GameMediator world(kLayout, kBaseX, kBaseY, 4, console);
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
    // ЛР4: журнал сценария — в консоль, текстом; объявлен ДО мира, значит, переживёт его
    ConsoleLogger console(createFormatter("text"));
    GameMediator world(kLayout, kBaseX, kBaseY, 4, console);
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
    // ЛР4: журнал сценария — в консоль, текстом; объявлен ДО мира, значит, переживёт его
    ConsoleLogger console(createFormatter("text"));
    GameMediator world(kLayout, kBaseX, kBaseY, 2, console);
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
        "Копия юнита не получает подписчиков: урон в копии ни до базы, ни до журнала не доходит — "
        "в журнале нет записи COMBAT.",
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

// ===================== ЛР3: общее для сценариев и игры =====================
// выполнить строку так, как её ввёл бы игрок: ввод, логи классов, итог ✓ / ✗
// путь один и для сценариев, и для главного экрана: processInput -> цепочка -> команда -> фасад
ActionResult play(GameFacade& game, const std::string& input) {
    std::cout << "> " << input << "\n";
    ActionResult result = game.processInput(input);
    for (const std::string& line : ui::resultLines(result)) {
        std::cout << line << "\n";
    }
    return result;
}

// ID юнитов сквозные на всю программу: после других сценариев первый юнит уже не #1
// поэтому сценарий берёт НАСТОЯЩИЙ ID по клетке, а не угадывает число
int unitIdAt(const GameFacade& game, int x, int y) {
    const Unit* unit = game.world().field().getUnit(x, y);
    return unit ? unit->id() : -1;
}

int objectIdAt(const GameFacade& game, int x, int y) {
    const NeutralObject* object = game.world().map().getNeutralObjectAt(x, y);
    return object ? object->id() : -1;
}

const Unit* unitAt(const GameFacade& game, int x, int y) {
    return game.world().field().getUnit(x, y);
}

// снимок всего, что может изменить команда: ресурсы, склады, здания, юниты с позициями и hp
// равные снимки до и после — значит, отказ не оставил побочных изменений
std::string snapshot(const GameFacade& game) {
    const Base& base = game.world().base();
    std::string text = "res " + std::to_string(base.resources()) + " total " + std::to_string(base.totalResources())
                     + " units " + std::to_string(base.unitCount()) + " buildings "
                     + std::to_string(base.buildings().size());
    for (const Unit& unit : game.world().field()) {
        text += " #" + std::to_string(unit.id()) + "@" + std::to_string(unit.x()) + "," + std::to_string(unit.y())
              + ":" + std::to_string(unit.health());
    }
    return text;
}

// ===================== Сценарии ЛР3 =====================

// 10. create и stats: строка -> цепочка -> команда -> фасад -> посредник -> прежние классы
void scenCreateAndStats() {
    ScenarioScreen screen("ЛР3 · 10. Команды create и stats");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    const Base& base = game.world().base();
    setWorldView(screen, game.world());

    screen.addStep("stats — пустая база",
        "Строка проходит по цепочке: Create, Move, Attack… — каждый обработчик видит чужое слово и передаёт "
        "дальше; StatsHandler узнаёт «stats» и создаёт StatsCommand. Команда вызывает GameFacade::getStats — "
        "только чтение.",
        [&]() {
            ActionResult result = play(game, "stats");
            std::cout << ui::check(result.ok() && base.unitCount() == 0 && base.resources() == 200,
                                   "юнитов 0, ресурсов 200") << "\n";
        });
    screen.addStep("create unit swordsman at 5,5",
        "CreateHandler -> CreateUnitCommand -> GameFacade::createUnit -> GameMediator -> прежняя фабрика пехоты "
        "и Base::createUnit: лимит, клетка через Proxy, подписка Observer. Юнит стоит 50.",
        [&]() {
            ActionResult result = play(game, "create unit swordsman at 5,5");
            std::cout << ui::check(result.ok() && base.unitCount() == 1 && base.resources() == 150,
                                   "Swordsman на (5, 5), ресурсов 150") << "\n";
        });
    screen.addStep("bowman в лес, tank в лес",
        "Лёгкого лучника лес пускает. Тяжёлого танка — нет: отказ даёт прокси клетки ДО оплаты, "
        "поэтому платим только за лучника.",
        [&]() {
            ActionResult bowman = play(game, "create unit bowman at 6,5");
            ActionResult tank = play(game, "create unit tank at 2,1");
            std::cout << ui::check(bowman.ok() && !tank.ok() && base.unitCount() == 2 && base.resources() == 100,
                                   "Bowman создан, Tank нет; ресурсов 100") << "\n";
        });
    screen.addStep("stats units и stats unit <id>",
        "Просмотр юнитов: позиции, ландшафт, hp, атака, броня. Обход поля — const-итератор ЛР1. "
        "ID берём настоящий — тот, что выдал юниту счётчик Unit.",
        [&]() {
            std::string before = snapshot(game);
            ActionResult all = play(game, "stats units");
            ActionResult one = play(game, "stats unit " + std::to_string(unitIdAt(game, 5, 5)));
            std::cout << ui::check(all.ok() && one.ok() && snapshot(game) == before,
                                   "оба запроса выполнены, мир не изменился") << "\n";
        });
    screen.run();
}

// 11. Ход и атака по реальным ID; лечение
void scenMoveAttackHeal() {
    ScenarioScreen screen("ЛР3 · 11. Ход, атака и лечение по ID");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    const Base& base = game.world().base();
    setWorldView(screen, game.world());
    int crossbowman = -1;
    int swordsman = -1;

    screen.addStep("Два юнита",
        "Crossbowman (атака 50, тяжёлый) и Swordsman (hp 100, броня 5). Дальше команды получают их ID.",
        [&]() {
            play(game, "create unit crossbowman at 1,0");
            play(game, "create unit swordsman at 4,0");
            crossbowman = unitIdAt(game, 1, 0);
            swordsman = unitIdAt(game, 4, 0);
            std::cout << ui::check(crossbowman > 0 && swordsman > 0, "Crossbowman #" + std::to_string(crossbowman)
                                   + ", Swordsman #" + std::to_string(swordsman)) << "\n";
        });
    screen.addStep("move: ход на 2 клетки",
        "MoveUnitCommand -> фасад -> посредник находит юнита по ID и вызывает прежний ход ЛР2: скорость от "
        "текущей клетки, проходимость через Proxy, занятость.",
        [&]() {
            ActionResult result = play(game, "move unit " + std::to_string(crossbowman) + " to 3,0");
            std::cout << ui::check(result.ok() && unitIdAt(game, 3, 0) == crossbowman, "Crossbowman в (3, 0)") << "\n";
        });
    screen.addStep("move: два отказа",
        "Слишком далеко и тяжёлый в лес. Отказ не меняет ни координаты юнита, ни занятость клеток.",
        [&]() {
            std::string before = snapshot(game);
            ActionResult far = play(game, "move unit " + std::to_string(swordsman) + " to 4,4");
            ActionResult forest = play(game, "move unit " + std::to_string(crossbowman) + " to 3,1");
            std::cout << ui::check(!far.ok() && !forest.ok() && snapshot(game) == before,
                                   "оба хода отклонены, все на местах") << "\n";
        });
    screen.addStep("attack: одна формула урона",
        "Посредник передаёт атаку в прежний Unit::attack: урон = max(0, 50 - 5) = 45. Броня вычитается один раз — "
        "в Armor::reduceDamage. База получает событие Damaged.",
        [&]() {
            ActionResult result = play(game, "attack unit " + std::to_string(crossbowman) + " target "
                                                 + std::to_string(swordsman));
            std::cout << ui::check(result.ok() && unitAt(game, 4, 0)->health() == 55, "hp Swordsman 100 -> 55") << "\n";
        });
    screen.addStep("heal: лечение соседа, не выше максимума",
        "Посредник применяет прежнюю HealStrategy (+25). Второй раз 80 + 25 = 105, но Health не даёт "
        "превысить максимум 100. Третий раз — отказ: юнит здоров.",
        [&]() {
            std::string command = "heal unit " + std::to_string(crossbowman) + " target " + std::to_string(swordsman);
            ActionResult first = play(game, command);
            ActionResult second = play(game, command);
            ActionResult third = play(game, command);
            std::cout << ui::check(first.ok() && second.ok() && !third.ok() && unitAt(game, 4, 0)->health() == 100,
                                   "hp 55 -> 80 -> 100, третье лечение отклонено") << "\n";
        });
    screen.addStep("Гибель: лимит освобождается один раз",
        "Три удара по 45: на третьем hp 0, юнит шлёт Destroyed один раз, посредник убирает его с поля. "
        "Четвёртая атака по тому же ID — отказ «нет юнита», счётчик базы не меняется.",
        [&]() {
            std::string command = "attack unit " + std::to_string(crossbowman) + " target " + std::to_string(swordsman);
            for (int i = 0; i < 3; ++i) {
                play(game, command);
            }
            ActionResult again = play(game, command);
            std::cout << ui::check(!again.ok() && base.unitCount() == 1 && unitAt(game, 4, 0) == nullptr,
                                   "юнитов 1, повторная атака отклонена") << "\n";
        });
    screen.run();
}

// 12. Здания, исследование, производство
void scenBuildResearchProduce() {
    ScenarioScreen screen("ЛР3 · 12. Здания, исследование, производство");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    game.placeObject(7, 0, std::make_unique<TreasureChest>());
    const Base& base = game.world().base();
    setWorldView(screen, game.world());
    int worker = -1;

    screen.addStep("Юнит и сундук: ресурсы на стройку",
        "Создаём Swordsman рядом с сундуком и собираем ресурсы: 200 - 50 + 100 = 250.",
        [&]() {
            play(game, "create unit swordsman at 6,0");
            worker = unitIdAt(game, 6, 0);
            play(game, "collect unit " + std::to_string(worker) + " from " + std::to_string(objectIdAt(game, 7, 0)));
            std::cout << ui::check(base.resources() == 250, "ресурсов 250") << "\n";
        });
    screen.addStep("build barracks at 3,3, build forge at 5,4",
        "BuildHandler -> BuildBuildingCommand -> фасад -> посредник проверяет карту -> база проверяет клетку и "
        "цену и только потом строит и списывает. Номера зданий: #1 и #2.",
        [&]() {
            ActionResult barracks = play(game, "build barracks at 3,3");
            ActionResult forge = play(game, "build forge at 5,4");
            int cost = buildingInfo(BuildingType::Barracks).cost + buildingInfo(BuildingType::Forge).cost;
            std::cout << ui::check(barracks.ok() && forge.ok() && base.buildings().size() == 2
                                       && base.resources() == 250 - cost,
                                   "два здания, ресурсов " + std::to_string(250 - cost)) << "\n";
        });
    screen.addStep("research attack_upgrade",
        "Исследование оплачивает склад кузницы, поэтому сначала выделяем ресурсы. Бонус получают и УЖЕ "
        "живые юниты: атака Swordsman растёт.",
        [&]() {
            const TechnologyInfo& tech = technologyInfo(Technology::AttackUpgrade);
            play(game, "distribute " + std::to_string(tech.cost) + " to 2");
            ActionResult result = play(game, "research attack_upgrade");
            int attack = unitAt(game, 6, 0)->attackPower();
            std::cout << ui::check(result.ok() && attack == 25 + tech.attackBonus,
                                   "атака Swordsman 25 -> " + std::to_string(attack)) << "\n";
        });
    screen.addStep("stats дважды — ничего не копится",
        "Показ статистики ничего не меняет, а бонус исследования задаётся, а не прибавляется.",
        [&]() {
            int before = unitAt(game, 6, 0)->attackPower();
            play(game, "stats research");
            play(game, "stats research");
            std::cout << ui::check(unitAt(game, 6, 0)->attackPower() == before, "атака та же") << "\n";
        });
    screen.addStep("produce swordsman in 1",
        "Посредник координирует: здание (умеет ли пехоту?) -> свободная соседняя клетка -> прежняя фабрика -> "
        "база (лимит, Proxy, Observer) -> оплата со склада казармы. Новый юнит сразу с бонусом исследования.",
        [&]() {
            play(game, "distribute " + std::to_string(Base::unitCost()) + " to 1");
            ActionResult result = play(game, "produce swordsman in 1");
            const Unit* produced = unitAt(game, 4, 3);
            std::cout << ui::check(result.ok() && produced && produced->attackPower() == unitAt(game, 6, 0)->attackPower()
                                       && base.findBuilding(1)->stock() == 0 && base.unitCount() == 2,
                                   "Swordsman в (4, 3) с тем же бонусом, склад казармы 0") << "\n";
        });
    screen.addStep("produce bowman in 1 — отказ",
        "Казарма производит только пехоту. Проверка до любых изменений: ни юнита, ни списания.",
        [&]() {
            std::string before = snapshot(game);
            ActionResult result = play(game, "produce bowman in 1");
            std::cout << ui::check(!result.ok() && snapshot(game) == before, "мир не изменился") << "\n";
        });
    screen.run();
}

// 13. Сбор ресурсов и распределение
void scenCollectDistribute() {
    ScenarioScreen screen("ЛР3 · 13. Сбор ресурсов и распределение");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    game.placeObject(7, 0, std::make_unique<TreasureChest>());
    game.placeObject(5, 1, std::make_unique<Trap>());
    const Base& base = game.world().base();
    setWorldView(screen, game.world());
    int worker = -1;
    int chest = objectIdAt(game, 7, 0);
    int trap = objectIdAt(game, 5, 1);

    screen.addStep("stats objects и юнит у сундука",
        "У нейтральных объектов теперь есть ID — по нему команда collect находит объект.",
        [&]() {
            play(game, "stats objects");
            play(game, "create unit swordsman at 6,0");
            worker = unitIdAt(game, 6, 0);
            std::cout << ui::check(worker > 0 && base.resources() == 150, "юнит рядом с сундуком, ресурсов 150") << "\n";
        });
    screen.addStep("collect: сундук",
        "Посредник проверяет, что юнит рядом и объект даёт ресурсы, и вызывает прежний interact сундука — "
        "работает ResourceStrategy.",
        [&]() {
            ActionResult result = play(game, "collect unit " + std::to_string(worker) + " from " + std::to_string(chest));
            std::cout << ui::check(result.ok() && base.resources() == 250, "ресурсов 150 -> 250") << "\n";
        });
    screen.addStep("collect ещё раз — повтор события",
        "Сундук одноразовый: второй сбор отклонён, ресурсы не начислены повторно.",
        [&]() {
            ActionResult result = play(game, "collect unit " + std::to_string(worker) + " from " + std::to_string(chest));
            std::cout << ui::check(!result.ok() && base.resources() == 250, "ресурсов по-прежнему 250") << "\n";
        });
    screen.addStep("collect с ловушки — отказ",
        "Ловушка не источник ресурсов: givesResources() у неё false. Посредник отказывает до interact — "
        "ловушка не срабатывает.",
        [&]() {
            std::string before = snapshot(game);
            ActionResult result = play(game, "collect unit " + std::to_string(worker) + " from " + std::to_string(trap));
            std::cout << ui::check(!result.ok() && snapshot(game) == before, "ни ресурсов, ни урона") << "\n";
        });
    screen.addStep("distribute 50 to 1",
        "Ресурсы переходят из свободных на склад казармы. Учёт один: свободные + склады = всего, сумма не меняется.",
        [&]() {
            play(game, "build barracks at 3,3");
            int total = base.totalResources();
            ActionResult result = play(game, "distribute 50 to 1");
            std::cout << ui::check(result.ok() && base.findBuilding(1)->stock() == 50 && base.totalResources() == total,
                                   "склад 50, всего " + std::to_string(total) + " — как до распределения") << "\n";
            play(game, "stats resources");
        });
    screen.addStep("distribute больше, чем есть — отказ",
        "Свободных ресурсов не хватает: ничего не переложено.",
        [&]() {
            std::string before = snapshot(game);
            ActionResult result = play(game, "distribute 1000 to 1");
            std::cout << ui::check(!result.ok() && snapshot(game) == before, "мир не изменился") << "\n";
        });
    screen.run();
}

// 14. Ошибки ввода и отказы без побочных изменений
void scenRefusals() {
    ScenarioScreen screen("ЛР3 · 14. Ошибки и отказы без побочных изменений");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    setWorldView(screen, game.world());
    std::string before;

    // проверить, что все строки отклонены и мир такой же, как до них
    auto allRefused = [&](const std::vector<std::string>& inputs) {
        bool refused = true;
        for (const std::string& input : inputs) {
            refused = !play(game, input).ok() && refused;
        }
        return refused && snapshot(game) == before;
    };

    screen.addStep("Подготовка: казарма в углу",
        "База (0, 0), казарма (1, 0), юниты в (2, 0) и (1, 1): у казармы не остаётся свободных соседних клеток. "
        "Ресурсов остаётся 40.",
        [&]() {
            play(game, "create unit swordsman at 2,0");
            play(game, "build barracks at 1,0");
            play(game, "create unit bowman at 1,1");
            before = snapshot(game);
            std::cout << ui::check(game.world().base().resources() == 40, "ресурсов 40") << "\n";
        });
    screen.addStep("Неизвестная команда и неверные аргументы",
        "Неизвестное слово не узнаёт ни один обработчик — «неизвестная команда». Известное слово с плохими "
        "аргументами — понятная ошибка формата от своего обработчика. Команда не создаётся.",
        [&]() {
            bool ok = allRefused({"fly to the moon", "move unit abc to 1,1", "create unit dragon at 3,3",
                                  "build barracks at 3", "distribute 0 to 1", "stats weather"});
            std::cout << ui::check(ok, "все отклонены, мир не изменился") << "\n";
        });
    screen.addStep("Нет такого ID, клетка вне карты",
        "Разбор прошёл, но посредник не находит юнита или здание, или клетка за краем карты. "
        "Проверка до изменения.",
        [&]() {
            std::string missing = std::to_string(kMissingId);
            bool ok = allRefused({"move unit " + missing + " to 3,3", "attack unit " + missing + " target "
                                      + std::to_string(unitIdAt(game, 2, 0)),
                                  "produce swordsman in 7", "build forge at 50,50"});
            std::cout << ui::check(ok, "все отклонены, мир не изменился") << "\n";
        });
    screen.addStep("Не хватает ресурсов",
        "Конюшня стоит " + std::to_string(buildingInfo(BuildingType::Stable).cost) + ", юнит — "
            + std::to_string(Base::unitCost()) + ", а свободно 40. Отказ не списывает ресурсы и не занимает лимит.",
        [&]() {
            bool ok = allRefused({"build stable at 5,5", "create unit tank at 4,4"});
            std::cout << ui::check(ok, "ничего не построено и не создано") << "\n";
        });
    screen.addStep("Нет свободной позиции",
        "Вокруг казармы занято — производить некуда. Строить на юните и ходить на здание тоже нельзя.",
        [&]() {
            bool ok = allRefused({"produce swordsman in 1", "build forge at 2,0",
                                  "move unit " + std::to_string(unitIdAt(game, 2, 0)) + " to 1,0"});
            std::cout << ui::check(ok, "все отклонены, мир не изменился") << "\n";
        });
    screen.run();
}

// ===================== Сценарии ЛР4 =====================
// выполнить команду и отдельно поймать всё, что она напечатала (журнал в консоли — тоже)
// перехват вложенный: внутри шага ScenarioScreen уже перехватывает std::cout,
// наш OutputCapture временно забирает поток себе, а в деструкторе возвращает его обратно шагу
Lines playCaptured(GameFacade& game, const std::string& input) {
    Lines lines;
    {
        OutputCapture capture;
        play(game, input);
        lines = capture.lines();
    }
    for (const std::string& line : lines) {
        std::cout << line << "\n"; // показать на экране шага то, что перехватили
    }
    return lines;
}

// есть ли строка, содержащая text
bool hasLine(const Lines& lines, const std::string& text) {
    return std::any_of(lines.begin(), lines.end(),
                       [&text](const std::string& line) { return line.find(text) != std::string::npos; });
}

// файл построчно; std::ifstream закроется сам на выходе из функции (RAII)
Lines readFileLines(const std::string& fileName) {
    Lines lines;
    std::ifstream file(fileName);
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    return lines;
}

// 15. Журнал в консоль, текстовый формат
void scenLogConsoleText() {
    ScenarioScreen screen("ЛР4 · 15. Журнал в консоль, текстовый формат");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    setWorldView(screen, game.world());
    int swordsman = -1;
    int crossbowman = -1;

    screen.addStep("set_logger console, set_format text",
        "Команды журнала проходят по той же цепочке обязанностей: SetLoggerHandler и SetFormatHandler создают "
        "команды, фасад вызывает LoggingProxy. Сами эти команды в журнал не пишутся — это настройка, а не игра. "
        "Создание юнитов пишет база: [BASE].",
        [&]() {
            bool logger = play(game, "set_logger console").ok();
            bool format = play(game, "set_format text").ok();
            Lines lines = playCaptured(game, "create unit swordsman at 5,5");
            play(game, "create unit crossbowman at 4,4");
            swordsman = unitIdAt(game, 5, 5);
            crossbowman = unitIdAt(game, 4, 4);
            std::cout << ui::check(logger && format && hasLine(lines, "[INFO] [USER] create unit swordsman")
                                       && hasLine(lines, "[INFO] [BASE] создан Swordsman"),
                                   "журнал включён; в консоли [USER] и [BASE]") << "\n";
        });
    screen.addStep("move unit <id> to 5,6",
        "Сначала запись USER — ввод игрока, потом UNIT — её последствие. Ход журналирует не посредник, а сам "
        "юнит: Unit::move шлёт событие Moved, подписчик UnitLogObserver переводит его в запись журнала.",
        [&]() {
            Lines lines = playCaptured(game, "move unit " + std::to_string(swordsman) + " to 5,6");
            std::cout << ui::check(hasLine(lines, "[USER] move unit") && hasLine(lines, "[UNIT:Swordsman]")
                                       && hasLine(lines, "перемещается в (5, 6)"),
                                   "записи USER и UNIT:Swordsman") << "\n";
        });
    screen.addStep("attack unit <crossbowman> target <swordsman>",
        "Одна атака — три записи из разных источников: ввод (USER), действие юнита (UNIT), урон (COMBAT). "
        "Каждый факт записан ровно один раз — посредник их не дублирует.",
        [&]() {
            Lines lines = playCaptured(game, "attack unit " + std::to_string(crossbowman) + " target "
                                                 + std::to_string(swordsman));
            std::cout << ui::check(hasLine(lines, "[USER] attack") && hasLine(lines, "[UNIT:Crossbowman]")
                                       && hasLine(lines, "[COMBAT]") && hasLine(lines, "hp 55/100"),
                                   "USER, UNIT:Crossbowman, COMBAT; у мечника hp 55/100") << "\n";
        });
    screen.run();
}

// 16. Журнал в файл, формат JSON
void scenLogFileJson() {
    const std::string kFile = "game_log.json";
    ScenarioScreen screen("ЛР4 · 16. Журнал в файл, формат JSON");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    setWorldView(screen, game.world());
    std::size_t recordsBefore = 0;

    screen.addStep("set_logger file " + kFile + ", set_format json",
        "LoggingProxy создаёт FileLogger: файл открывается в конструкторе (RAII). Если открыть не удалось — "
        "исключение, и прокси оставляет прежний логгер. Файл перед сценарием удалён, чтобы записи были только наши.",
        [&]() {
            std::remove(kFile.c_str());
            bool logger = play(game, "set_logger file " + kFile).ok();
            bool format = play(game, "set_format json").ok();
            std::cout << ui::check(logger && format, "журнал: файл " + kFile + ", формат json") << "\n";
        });
    screen.addStep("build barracks at 3,3",
        "В консоли — только ввод и итог команды, записей журнала нет. Записи ушли в файл: по одному JSON-объекту "
        "на строку, строки экранированы сериализатором.",
        [&]() {
            Lines console = playCaptured(game, "build barracks at 3,3");
            Lines file = readFileLines(kFile);
            std::cout << "  содержимое " << kFile << ":\n";
            for (const std::string& line : file) {
                std::cout << "  " << line << "\n";
            }
            recordsBefore = file.size();
            std::cout << ui::check(!hasLine(console, "[USER]") && !hasLine(console, "\"source\""),
                                   "в консоли записей журнала нет") << "\n";
            std::cout << ui::check(hasLine(file, "\"source\":\"USER\",\"message\":\"build barracks at 3,3\"")
                                       && hasLine(file, "\"source\":\"BASE\""),
                                   "в файле записи USER и BASE") << "\n";
        });
    screen.addStep("set_logger console, затем stats",
        "Прокси заменяет получателя: прежний FileLogger удаляется, деструктор std::ofstream закрывает файл. "
        "Новые записи идут в консоль, файл больше не растёт. Формат остался JSON: его хранит прокси "
        "и сам передаёт новому логгеру.",
        [&]() {
            play(game, "set_logger console");
            Lines console = playCaptured(game, "stats");
            std::cout << ui::check(hasLine(console, "\"source\":\"USER\",\"message\":\"stats\"")
                                       && readFileLines(kFile).size() == recordsBefore,
                                   "запись USER stats в консоли (JSON), в файле по-прежнему "
                                       + std::to_string(recordsBefore) + " записи") << "\n";
        });
    screen.run();
}

// 17. Гибель юнита (ALERT), отключение и повторное включение журнала
void scenLogAlertAndNull() {
    ScenarioScreen screen("ЛР4 · 17. ALERT, отключение журнала и повторное включение");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    const Base& base = game.world().base();
    setWorldView(screen, game.world());
    int swordsman = -1;
    int crossbowman = -1;

    screen.addStep("Мечник и арбалетчик",
        "Арбалетчик (атака 50) против мечника (hp 100, броня 5): по 45 урона за выстрел.",
        [&]() {
            play(game, "create unit swordsman at 5,5");
            play(game, "create unit crossbowman at 4,4");
            swordsman = unitIdAt(game, 5, 5);
            crossbowman = unitIdAt(game, 4, 4);
            std::cout << ui::check(swordsman > 0 && crossbowman > 0, "оба юнита на поле") << "\n";
        });
    screen.addStep("Три выстрела — гибель",
        "Destroyed — событие уровня ALERT из источника COMBAT. Затем база пишет, что место освободилось.",
        [&]() {
            std::string attack = "attack unit " + std::to_string(crossbowman) + " target " + std::to_string(swordsman);
            play(game, attack);
            play(game, attack);
            Lines lines = playCaptured(game, attack);
            std::cout << ui::check(hasLine(lines, "[ALERT] [COMBAT] Swordsman (ID=" + std::to_string(swordsman)
                                                      + ") уничтожен!"),
                                   "[ALERT] [COMBAT] ... уничтожен!") << "\n";
        });
    screen.addStep("set_logger null, create unit swordsman",
        "NullLogger — «нулевой объект»: игра пишет в журнал как обычно, но записи никуда не уходят. "
        "Юнит при этом создаётся — журнал не влияет на игру.",
        [&]() {
            play(game, "set_logger null");
            int units = base.unitCount();
            Lines lines = playCaptured(game, "create unit swordsman at 5,5");
            std::cout << ui::check(!hasLine(lines, "[USER]") && !hasLine(lines, "[BASE]")
                                       && base.unitCount() == units + 1,
                                   "записей нет, юнит создан") << "\n";
        });
    screen.addStep("set_logger console, stats",
        "Журнал включён снова — с тем же форматом, что был до отключения: формат хранит прокси, а не логгер.",
        [&]() {
            play(game, "set_logger console");
            Lines lines = playCaptured(game, "stats");
            std::cout << ui::check(hasLine(lines, "[INFO] [USER] stats"), "[INFO] [USER] stats") << "\n";
        });
    screen.run();
}

// 18. Смена формата на лету
void scenLogSwitchFormat() {
    ScenarioScreen screen("ЛР4 · 18. Смена формата на лету: CSV -> текст");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    game.placeObject(7, 0, std::make_unique<TreasureChest>());
    game.placeObject(7, 2, std::make_unique<TreasureChest>());
    setWorldView(screen, game.world());
    int worker = -1;
    int firstChest = objectIdAt(game, 7, 0);
    int secondChest = objectIdAt(game, 7, 2);

    screen.addStep("set_format csv, collect",
        "Прокси передаёт новый форматтер текущему логгеру — сам логгер не меняется. "
        "CSV: поля через ';', разделитель внутри полей заменён пробелом.",
        [&]() {
            play(game, "create unit swordsman at 7,1");
            worker = unitIdAt(game, 7, 1);
            play(game, "set_format csv");
            Lines lines = playCaptured(game, "collect unit " + std::to_string(worker) + " from "
                                                 + std::to_string(firstChest));
            std::cout << ui::check(hasLine(lines, ";INFO;USER;collect unit") && hasLine(lines, ";INFO;UNIT:Swordsman;"),
                                   "записи в CSV") << "\n";
        });
    screen.addStep("set_format text, collect",
        "Та же команда для второго сундука — уже текстом. Логгер всё тот же ConsoleLogger.",
        [&]() {
            play(game, "set_format text");
            Lines lines = playCaptured(game, "collect unit " + std::to_string(worker) + " from "
                                                 + std::to_string(secondChest));
            std::cout << ui::check(hasLine(lines, "[INFO] [USER] collect unit")
                                       && hasLine(lines, "[INFO] [UNIT:Swordsman]"),
                                   "записи в тексте") << "\n";
        });
    screen.run();
}

// ===================== Сценарии ЛР5 =====================
// после load фасад держит ДРУГОЙ мир: экран сценария спрашивает game.world() при каждой отрисовке,
// а не хранит ссылку на старый мир, как setWorldView
void setGameView(ScenarioScreen& screen, const GameFacade& game) {
    screen.setView(
        [&game]() {
            Lines lines = ui::mapLines(game.world());
            lines.push_back("");
            append(lines, ui::shortLegendLines());
            return lines;
        },
        [&game]() {
            Lines lines = {ui::baseLine(game.world()) + "   ход " + std::to_string(game.world().turn())};
            append(lines, ui::buildingLines(game.world()));
            append(lines, ui::unitLines(game.world()));
            return lines;
        });
}

// мир для сохранения: объекты всех видов, юнит, кузница со складом, изученная технология, пять ходов
// возвращает ID мечника; команды идут через processInput — как их ввёл бы игрок
int prepareSaveWorld(GameFacade& game) {
    game.placeObject(7, 0, std::make_unique<TreasureChest>());
    game.placeObject(8, 6, std::make_unique<Trap>());
    game.placeObject(4, 4, std::make_unique<Altar>());
    game.placeObject(9, 2, std::make_unique<EnergySource>());
    play(game, "create unit swordsman at 5,5");
    int swordsman = unitIdAt(game, 5, 5);
    play(game, "move unit " + std::to_string(swordsman) + " to 5,7");
    play(game, "build forge at 3,3");
    play(game, "distribute 50 to " + std::to_string(game.world().base().buildings().front().id()));
    play(game, "research armor_upgrade"); // платит склад кузницы: 50 -> 10
    return swordsman;
}

// показать заголовок и начало тела файла сохранения
void printSaveFile(const std::string& fileName, std::size_t count) {
    Lines lines = readFileLines(fileName);
    std::cout << "  " << fileName << " (первые строки):\n";
    for (std::size_t i = 0; i < lines.size() && i < count; ++i) {
        std::cout << "  " << ui::paint(lines[i], i < 3 ? "1" : "90") << "\n";
    }
}

// весь файл в строку — байты как есть
std::string readBytes(const std::string& fileName) {
    std::ifstream file(fileName, std::ios::binary); // RAII
    std::ostringstream bytes;
    bytes << file.rdbuf();
    return bytes.str();
}

// заменить один байт файла на месте; std::fstream закроется на выходе из функции (RAII)
bool patchByte(const std::string& fileName, std::size_t offset, char value) {
    std::fstream file(fileName, std::ios::in | std::ios::out | std::ios::binary);
    if (!file) {
        return false;
    }
    file.seekp(static_cast<std::streamoff>(offset));
    file.put(value);
    return static_cast<bool>(file);
}

// копия файла с заменённым фрагментом — для разных видов порчи
bool writeCorrupted(const std::string& from, const std::string& to, const std::string& what, const std::string& with) {
    std::string bytes = readBytes(from);
    std::size_t at = bytes.find(what);
    if (at == std::string::npos) {
        return false;
    }
    bytes.replace(at, what.size(), with);
    std::ofstream file(to, std::ios::binary | std::ios::trunc); // RAII
    file << bytes;
    return static_cast<bool>(file);
}

std::size_t countLines(const Lines& lines, const std::string& text) {
    return static_cast<std::size_t>(std::count_if(lines.begin(), lines.end(), [&text](const std::string& line) {
        return line.find(text) != std::string::npos;
    }));
}

// 19. Сохранение текущего состояния
void scenSave() {
    const std::string kFile = "game1.sav";
    ScenarioScreen screen("ЛР5 · 19. Сохранение: save " + kFile);
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    setGameView(screen, game);

    screen.addStep("Игра: юнит, ход, кузница, склад, исследование",
        "Готовим мир, где есть все пять категорий: юниты, база со зданием и складом, карта с лесом и болотом, "
        "нейтральные объекты всех четырёх видов, прогресс (ход и изученная технология). Каждая успешная "
        "команда игрока — один ход.",
        [&]() {
            int swordsman = prepareSaveWorld(game);
            std::cout << ui::check(unitIdAt(game, 5, 7) == swordsman && game.world().turn() == 5
                                       && game.world().base().isResearched(Technology::ArmorUpgrade),
                                   "мечник в (5, 7), доспехи изучены, ход 5") << "\n";
        });
    screen.addStep("save " + kFile,
        "SaveHandler -> SaveCommand -> GameFacade::saveGame: createMemento() снимает данные мира в GameMemento, "
        "GameSaver пишет заголовок (сигнатура, версия, CRC-32) и JSON через AtomicFileWriter: сначала во "
        "временный .tmp, потом одним rename на место. Мир при сохранении не меняется.",
        [&]() {
            std::remove(kFile.c_str());
            std::string before = snapshot(game);
            ActionResult result = play(game, "save " + kFile);
            printSaveFile(kFile, 14);
            std::cout << ui::check(result.ok() && FileValidator::validate(kFile) && snapshot(game) == before,
                                   "файл записан и проходит проверку; мир не изменился") << "\n";
        });
    screen.run();
}

// 20. Загрузка сохранённого состояния в другой, свежий мир
void scenLoad() {
    const std::string kFile = "game1.sav";
    ScenarioScreen screen("ЛР5 · 20. Загрузка: load " + kFile + ", stats units");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits); // на экране — этот, пока пустой мир
    setGameView(screen, game);
    std::string savedUnits;
    std::string savedObjects;
    std::uint32_t savedChecksum = 0;

    screen.addStep("Другой мир делает ход и сохраняется",
        "Сценарий не зависит от 19-го: в стороне создаётся мир A, играется, сохраняется в " + kFile
        + ". Запоминаем его юнитов, объекты и контрольную сумму. На экране — мир B: пустой.",
        [&]() {
            GameFacade other(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
            other.setLogger("null", ""); // мир A играет молча
            {
                OutputCapture quiet; // команды мира A не печатаем
                prepareSaveWorld(other);
            }
            ActionResult result = other.saveGame(kFile);
            savedUnits = other.getStats(StatsSection::Units).message();
            savedObjects = other.getStats(StatsSection::Objects).message();
            savedChecksum = other.createMemento().checksum();
            std::cout << "  мир A сохранён: " << result.message() << "\n";
            std::cout << "  юниты мира A:\n  " << savedUnits << "\n";
            std::cout << ui::check(result.ok() && game.world().base().unitCount() == 0, "мир B пока пуст") << "\n";
        });
    screen.addStep("load " + kFile,
        "GameLoader читает файл (RAII), FileValidator проверяет сигнатуру, версию и CRC-32, JSON разбирается и "
        "проверяется полностью, получается GameMemento. GameFacade::restore собирает из него НОВЫЙ мир в стороне "
        "и только потом подменяет старый: unique_ptr переставляется одной операцией без исключений.",
        [&]() {
            ActionResult result = play(game, "load " + kFile);
            std::cout << ui::check(result.ok() && game.createMemento().checksum() == savedChecksum,
                                   "загружено; снимок мира B совпадает с сохранённым байт в байт") << "\n";
        });
    screen.addStep("stats units, stats objects",
        "Позиции, hp, атака и броня (с бонусом исследования), ID юнитов и объектов, использованность объектов — "
        "такие же, как в мире A.",
        [&]() {
            ActionResult units = play(game, "stats units");
            ActionResult objects = play(game, "stats objects");
            std::cout << ui::check(units.message() == savedUnits && objects.message() == savedObjects,
                                   "юниты и объекты совпадают с миром A") << "\n";
        });
    screen.run();
}

// 21. Загрузка повреждённого файла
void scenLoadCorrupted() {
    const std::string kFile = "game1.sav";
    const std::string kBroken = "game1_broken.sav";
    ScenarioScreen screen("ЛР5 · 21. Загрузка повреждённого файла");
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    setGameView(screen, game);
    int swordsman = -1;

    screen.addStep("save " + kFile + ", затем ещё ход",
        "Сохраняем мир, потом делаем ход: теперь мир отличается от файла — так видно, что неудачная загрузка "
        "ничего в нём не меняет.",
        [&]() {
            swordsman = prepareSaveWorld(game);
            ActionResult result = play(game, "save " + kFile);
            play(game, "move unit " + std::to_string(swordsman) + " to 6,6");
            std::cout << ui::check(result.ok() && unitIdAt(game, 6, 6) == swordsman, "сохранено; мечник ушёл в (6, 6)")
                      << "\n";
        });
    screen.addStep("Портим один байт в " + kFile,
        "Как «читер» в редакторе: hp мечника 100 -> 900. Меняется ровно один байт тела; заголовок не тронут. "
        "Файл открывается std::fstream и закрывается сам на выходе из функции (RAII).",
        [&]() {
            std::string bytes = readBytes(kFile);
            std::size_t at = bytes.find("\"health\": 100");
            bool patched = at != std::string::npos && patchByte(kFile, at + 10, '9');
            std::cout << "  байт " << at + 10 << ": '1' -> '9'\n";
            std::cout << ui::check(patched && !FileValidator::validate(kFile), "файл больше не проходит проверку")
                      << "\n";
        });
    screen.addStep("load " + kFile,
        "FileValidator считает CRC-32 тела и сравнивает с заголовком — не совпало. Загрузка отменяется ДО разбора "
        "JSON; журнал пишет ERROR из источника LOAD; мир остаётся прежним (мечник в (6, 6)).",
        [&]() {
            std::string before = snapshot(game);
            Lines lines = playCaptured(game, "load " + kFile);
            std::cout << ui::check(hasLine(lines, "контрольная сумма не совпадает") && hasLine(lines, "[ERROR] [LOAD]")
                                       && snapshot(game) == before,
                                   "отказ с причиной; мир не изменился") << "\n";
        });
    screen.addStep("Другие виды порчи",
        "Чужая сигнатура и неизвестная версия формата ловятся ещё раньше — по строкам заголовка.",
        [&]() {
            std::string before = snapshot(game);
            bool signature = writeCorrupted(kFile, kBroken, "GAME_SAVE_V1", "GAME_SAVE_V9");
            Lines first = playCaptured(game, "load " + kBroken);
            bool version = writeCorrupted(kFile, kBroken, "version 1", "version 2");
            Lines second = playCaptured(game, "load " + kBroken);
            std::remove(kBroken.c_str());
            std::cout << ui::check(signature && version && hasLine(first, "это не файл сохранения")
                                       && hasLine(second, "версия формата 2 не поддерживается")
                                       && snapshot(game) == before,
                                   "оба файла отклонены; мир не изменился") << "\n";
        });
    screen.run();
}

// 22. Сохранение во время игры и продолжение без перезапуска
void scenSaveAttackLoad() {
    const std::string kFile = "mid.sav";
    ScenarioScreen screen("ЛР5 · 22. save " + kFile + ", attack, load " + kFile);
    GameFacade game(kLab3Layout, kBaseX, kBaseY, kLab3MaxUnits);
    setGameView(screen, game);
    int swordsman = -1;
    int crossbowman = -1;
    std::string attack;

    screen.addStep("Два юнита, save " + kFile,
        "Арбалетчик (атака 50) и мечник (hp 100, броня 5). Сохраняемся посреди игры.",
        [&]() {
            play(game, "create unit swordsman at 5,5");
            play(game, "create unit crossbowman at 4,4");
            swordsman = unitIdAt(game, 5, 5);
            crossbowman = unitIdAt(game, 4, 4);
            attack = "attack unit " + std::to_string(crossbowman) + " target " + std::to_string(swordsman);
            ActionResult result = play(game, "save " + kFile);
            std::cout << ui::check(result.ok() && game.world().turn() == 2, "сохранено на ходу 2") << "\n";
        });
    screen.addStep("attack: мечник ранен",
        "Игра продолжается после сохранения как обычно.",
        [&]() {
            play(game, attack);
            std::cout << ui::check(unitAt(game, 5, 5)->health() == 55 && game.world().turn() == 3,
                                   "hp мечника 55, ход 3") << "\n";
        });
    screen.addStep("load " + kFile,
        "Мир заменяется целиком: мечник снова с hp 100, ход снова 2. ID юнитов прежние — команды с этими ID "
        "работают дальше без перезапуска программы.",
        [&]() {
            ActionResult result = play(game, "load " + kFile);
            std::cout << ui::check(result.ok() && unitIdAt(game, 5, 5) == swordsman
                                       && unitAt(game, 5, 5)->health() == 100 && game.world().turn() == 2,
                                   "hp 100, ход 2, ID прежние") << "\n";
        });
    screen.addStep("attack ещё раз: подписки восстановлены один раз",
        "Связи юнитов (журнал UnitLogObserver и база) не хранятся в файле: при сборке мира база подписывается на "
        "каждого юнита заново, ровно один раз. Одна атака — одна запись UNIT и одна COMBAT, без дублей.",
        [&]() {
            Lines lines = playCaptured(game, attack);
            std::cout << ui::check(countLines(lines, "[UNIT:Crossbowman]") == 1 && countLines(lines, "[COMBAT]") == 1
                                       && unitAt(game, 5, 5)->health() == 55,
                                   "по одной записи UNIT и COMBAT; hp 55") << "\n";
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

// строка без пробелов по краям — для служебных слов программы
std::string trim(const std::string& text) {
    std::size_t begin = text.find_first_not_of(" \t");
    if (begin == std::string::npos) {
        return "";
    }
    std::size_t end = text.find_last_not_of(" \t");
    return text.substr(begin, end - begin + 1);
}

// ===================== Сценарии на весь экран =====================
constexpr int kScenarioCount = 22;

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
        case 10: scenCreateAndStats(); break;
        case 11: scenMoveAttackHeal(); break;
        case 12: scenBuildResearchProduce(); break;
        case 13: scenCollectDistribute(); break;
        case 14: scenRefusals(); break;
        case 15: scenLogConsoleText(); break;
        case 16: scenLogFileJson(); break;
        case 17: scenLogAlertAndNull(); break;
        case 18: scenLogSwitchFormat(); break;
        case 19: scenSave(); break;
        case 20: scenLoad(); break;
        case 21: scenLoadCorrupted(); break;
        case 22: scenSaveAttackLoad(); break;
        default: break; // номер уже проверен в main
    }
}

// правая колонка при выборе сценария: список вместо подсказки
std::vector<std::string> scenarioLines() {
    return {
        ui::paint("ЛР1", "1"),
        "  1  создание поля + фабрики",
        "  2  глубокое копирование",
        "  3  перемещение поля",
        "  4  обход итератором",
        "  5  удаление во время обхода",
        ui::paint("ЛР2", "1"),
        "  6  база: создание юнитов",
        "  7  ландшафт и Proxy",
        "  8  нейтральные объекты и Strategy",
        "  9  гибель юнита и Observer",
        ui::paint("ЛР3", "1"),
        " 10  create и stats",
        " 11  ход, атака, лечение по ID",
        " 12  здания, исследование, производство",
        " 13  сбор и распределение ресурсов",
        " 14  ошибки и отказы",
        ui::paint("ЛР4", "1"),
        " 15  журнал: консоль, текст",
        " 16  журнал: файл, JSON",
        " 17  ALERT, null и обратно",
        " 18  формат на лету: CSV -> текст",
        ui::paint("ЛР5", "1"),
        " 19  сохранение: save game1.sav",
        " 20  загрузка: load + stats units",
        " 21  повреждённый файл",
        " 22  save, attack, load",
        "",
        ui::paint(" номер + Enter — запустить", "90"),
        ui::paint(" пустой Enter — назад", "90"),
    };
}

// ===================== Главный экран: игра ЛР3 =====================
// мир игры; unique_ptr — чтобы пересоздать мир командой new
// (GameFacade нельзя копировать и перемещать: внутри посредник, а база держит ссылки на его поля)
std::unique_ptr<GameFacade> makeGame() {
    auto game = std::make_unique<GameFacade>(kSandboxLayout, kBaseX, kBaseY, kSandboxMaxUnits);
    game->placeObject(6, 1, std::make_unique<Altar>());
    game->placeObject(13, 16, std::make_unique<Altar>());
    game->placeObject(14, 0, std::make_unique<TreasureChest>());
    game->placeObject(18, 18, std::make_unique<TreasureChest>());
    game->placeObject(9, 6, std::make_unique<Trap>());
    game->placeObject(7, 10, std::make_unique<Trap>());
    game->placeObject(2, 4, std::make_unique<EnergySource>());
    game->placeObject(17, 4, std::make_unique<EnergySource>());
    return game;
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

// выполнить ввод игрока и всё, что напечатали классы, отправить в журнал
void runCommand(GameFacade& game, const std::string& input, std::deque<std::string>& journal) {
    std::vector<std::string> lines;
    {
        // пока capture жив, std::cout пишет в буфер; на выходе из блока поток вернётся на место
        OutputCapture capture;
        try {
            play(game, input);
        } catch (const std::exception& e) {
            // сюда попадает только ошибка программы: ошибки игрока фасад возвращает как ActionResult
            std::cout << "Ошибка: " << e.what() << "\n";
        }
        lines = capture.lines();
    }
    addToJournal(journal, lines);
}

// правая колонка: база, здания и короткая подсказка; полный формат команд — help
std::vector<std::string> sidePanel(const GameFacade& game) {
    const Base& base = game.world().base();
    int researched = 0;
    for (const TechnologyInfo& info : allTechnologies()) {
        researched += base.isResearched(info.technology) ? 1 : 0;
    }
    std::vector<std::string> lines = {
        ui::paint("БАЗА", "1") + "   ход " + std::to_string(game.world().turn()),
        " юнитов " + std::to_string(base.unitCount()) + "/" + std::to_string(base.maxUnits())
            + "   изучено " + std::to_string(researched) + "/" + std::to_string(allTechnologies().size()),
        " ресурсы " + std::to_string(base.resources()) + " (всего " + std::to_string(base.totalResources()) + ")",
    };
    append(lines, ui::buildingLines(game.world()));
    append(lines, {
        "",
        ui::paint("КОМАНДЫ", "1") + ui::paint("  help — форматы", "90"),
        " create  move  attack  collect  heal",
        " build  research  distribute  produce",
        " stats [units|buildings|resources|",
        "        research|objects|unit <id>]",
        " set_logger console|null|file <имя>",
        " set_format text|json|csv",
        " save <файл>   load <файл>",
        "",
        ui::paint("ПРОГРАММА", "1"),
        " scenarios  new  quit",
        "",
    });
    append(lines, ui::legendLines());
    return lines;
}

// ===================== main =====================
// главный цикл: прочитать строку -> GameFacade::processInput -> показать итог в журнале
int main() {
    std::unique_ptr<GameFacade> game = makeGame();
    std::deque<std::string> journal = {
        "ЛР5: введите команду, например «create unit swordsman at 3,2», или help.",
        "журнал: set_logger console|null|file <имя>, set_format text|json|csv.",
        "save <файл> / load <файл> — сохранить и загрузить игру в любой момент.",
        "scenarios — сценарии ЛР1–ЛР5, new — новый мир, quit — выход.",
    };

    while (true) {
        ui::drawScreen(ui::mapLines(game->world()), sidePanel(*game),
                       std::vector<std::string>(journal.begin(), journal.end()));

        std::string line;
        if (!readLine("\n> ", line)) {
            return 0;
        }
        // служебные слова программы — не игровые команды, в цепочку их не отдаём
        std::string word = trim(line);
        if (word == "quit" || word == "exit") {
            return 0;
        }
        if (word == "new") {
            game = makeGame(); // старый мир удалится сам: unique_ptr
            journal.clear();
            addToJournal(journal, {"> new", "  новый мир"});
            continue;
        }
        if (word == "scenarios") {
            ui::drawScreen(ui::mapLines(game->world()), scenarioLines(),
                           std::vector<std::string>(journal.begin(), journal.end()));
            if (!readLine("\nНомер сценария (1–" + std::to_string(kScenarioCount) + "), пустой Enter — назад: ", line)) {
                return 0;
            }
            std::vector<int> values;
            if (line.empty()) {
                continue;
            }
            if (!parseInts(line, values, 1) || values[0] < 1 || values[0] > kScenarioCount) {
                addToJournal(journal, {"Нет такого сценария: " + line});
                continue;
            }
            runScenario(values[0]);
            continue;
        }
        runCommand(*game, line, journal);
    }
}
