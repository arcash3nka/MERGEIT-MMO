#include "game/GameFacade.h"
#include <cctype>    // std::tolower
#include <sstream>   // std::istringstream — разбить строку на слова
#include <stdexcept> // std::invalid_argument, std::runtime_error
#include <utility>   // std::move
#include "handlers/BaseHandlers.h"
#include "handlers/CommandError.h"
#include "handlers/InfoHandlers.h"
#include "handlers/LogHandlers.h"
#include "handlers/SaveLoadHandlers.h"
#include "handlers/UnitHandlers.h"
#include "logging/LogFactory.h"
#include "neutral/NeutralObject.h"
#include "save/GameLoader.h"
#include "save/GameSaver.h"
#include "save/SaveFormat.h"

namespace {
    // слова команды в нижнем регистре: «Move Unit 1 To 2,3» == «move unit 1 to 2,3»
    Words splitWords(const std::string& input) {
        Words words;
        std::istringstream stream(input);
        std::string word;
        while (stream >> word) {
            for (char& c : word) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            words.push_back(word);
        }
        return words;
    }

    std::string point(int x, int y) {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ")";
    }

    // одна строка про юнита: ID, вид, клетка, ландшафт, hp, атака, броня
    std::string unitLine(const Unit& unit, const TerrainMap& map) {
        std::string line = "#" + std::to_string(unit.id()) + " " + unit.getType() + " " + point(unit.x(), unit.y())
                         + " " + map.terrainAt(unit.x(), unit.y()).name()
                         + "  hp " + std::to_string(unit.health()) + "/" + std::to_string(unit.maxHealth())
                         + "  атака " + std::to_string(unit.attackPower())
                         + "  броня " + std::to_string(unit.armor());
        return line;
    }

    // слова обратно в одну строку — так ввод попадает в журнал в едином виде
    std::string joinWords(const Words& words) {
        std::string text;
        for (const std::string& word : words) {
            text += (text.empty() ? "" : " ") + word;
        }
        return text;
    }

    // склеить строки через перевод строки — сообщение ActionResult бывает многострочным
    std::string joinLines(const std::vector<std::string>& lines) {
        std::string text;
        for (const std::string& line : lines) {
            text += (text.empty() ? "" : "\n") + line;
        }
        return text;
    }
}

GameFacade::GameFacade(const std::vector<std::string>& layout, int baseX, int baseY, int baseMaxUnits)
    : logger_(createLogger("console", "", createFormatter("text")), createFormatter("text")),
      mediator_(std::make_unique<GameMediator>(layout, baseX, baseY, baseMaxUnits, logger_)),
      chain_(buildChain()) {}

std::unique_ptr<Handler> GameFacade::buildChain() {
    // порядок звеньев не влияет на результат: у каждого своё первое слово
    std::unique_ptr<Handler> first = std::make_unique<CreateHandler>();
    first->setNext(std::make_unique<MoveHandler>())
        .setNext(std::make_unique<AttackHandler>())
        .setNext(std::make_unique<CollectHandler>())
        .setNext(std::make_unique<HealHandler>())
        .setNext(std::make_unique<BuildHandler>())
        .setNext(std::make_unique<ResearchHandler>())
        .setNext(std::make_unique<DistributeHandler>())
        .setNext(std::make_unique<ProduceHandler>())
        .setNext(std::make_unique<StatsHandler>())
        .setNext(std::make_unique<HelpHandler>())
        .setNext(std::make_unique<SetLoggerHandler>())
        .setNext(std::make_unique<SetFormatHandler>())
        .setNext(std::make_unique<SaveHandler>())   // ЛР5
        .setNext(std::make_unique<LoadHandler>());  // ЛР5
    return first;
}

void GameFacade::logUser(LogLevel level, const std::string& message) {
    logger_.log(LogEvent(level, "USER", message));
}

ActionResult GameFacade::processInput(const std::string& input) {
    Words words = splitWords(input);
    if (words.empty()) {
        return ActionResult::failure("пустая команда — help покажет список");
    }
    const std::string line = joinWords(words); // ввод в нижнем регистре и с одиночными пробелами

    std::unique_ptr<Command> command;
    try {
        command = chain_->handle(words);
    } catch (const CommandError& error) {
        // команда узнана, но аргументы неверные: объекта команды нет — выполнять нечего
        logUser(LogLevel::Warning, line + " — " + error.what());
        return ActionResult::failure(error.what());
    }
    if (!command) {
        logUser(LogLevel::Warning, line + " — неизвестная команда");
        return ActionResult::failure("неизвестная команда «" + words[0] + "» — help покажет список");
    }

    if (!command->isJournaled()) {
        return command->execute(*this); // настройка журнала: в журнал не пишется
    }
    logUser(LogLevel::Info, line);
    ActionResult result = command->execute(*this); // команда вызовет один из прикладных методов ниже
    if (!result.ok()) {
        logUser(LogLevel::Warning, "отказ: " + result.message());
    }
    return result;
}

ActionResult GameFacade::countTurn(ActionResult result) {
    if (result.ok()) {
        mediator_->endTurn();
    }
    return result;
}

// ===================== журнал =====================

ActionResult GameFacade::setLogger(const std::string& type, const std::string& fileName) {
    try {
        logger_.setLoggerFromString(type, fileName);
    } catch (const std::invalid_argument& error) {
        return ActionResult::failure(error.what());
    } catch (const std::runtime_error& error) {
        return ActionResult::failure(std::string(error.what()) + " — журнал не изменён");
    }
    return ActionResult::success(fileName.empty() ? "журнал: " + type : "журнал: файл " + fileName);
}

ActionResult GameFacade::setFormat(const std::string& type) {
    try {
        logger_.setFormatterFromString(type);
    } catch (const std::invalid_argument& error) {
        return ActionResult::failure(error.what());
    }
    return ActionResult::success("формат журнала: " + type);
}

// ===================== прикладные операции: делегирование посреднику =====================

ActionResult GameFacade::createUnit(UnitType type, Cell cell) {
    return countTurn(mediator_->createUnit(type, cell));
}

ActionResult GameFacade::moveUnit(int unitId, Cell to) {
    return countTurn(mediator_->moveUnitById(unitId, to));
}

ActionResult GameFacade::attack(int attackerId, int targetId) {
    return countTurn(mediator_->attackById(attackerId, targetId));
}

ActionResult GameFacade::collectResource(int unitId, int objectId) {
    return countTurn(mediator_->collectResource(unitId, objectId));
}

ActionResult GameFacade::heal(int healerId, int targetId) {
    return countTurn(mediator_->heal(healerId, targetId));
}

ActionResult GameFacade::buildBuilding(BuildingType type, Cell cell) {
    return countTurn(mediator_->buildBuilding(type, cell));
}

ActionResult GameFacade::research(Technology technology) {
    return countTurn(mediator_->research(technology));
}

ActionResult GameFacade::distributeResources(int buildingId, int amount) {
    return countTurn(mediator_->distributeResources(buildingId, amount));
}

ActionResult GameFacade::produceUnit(UnitType type, int buildingId, std::optional<Cell> at) {
    return countTurn(mediator_->produceUnit(type, buildingId, at));
}

// ===================== ЛР5: снимок, сохранение, загрузка =====================

GameMemento GameFacade::createMemento() const {
    return mediator_->createMemento();
}

void GameFacade::restore(const GameMemento& memento) {
    // 1. новый мир — в стороне; исключение здесь не трогает текущий мир,
    //    а недособранный мир удаляется сам (unique_ptr + деструкторы полей)
    std::unique_ptr<GameMediator> fresh = std::make_unique<GameMediator>(memento, logger_);
    // 2. подмена: перемещение unique_ptr не бросает исключений — замена «всё или ничего»
    //    старый мир удаляется здесь же: база отписывается от своих юнитов, потом удаляются поле и карта
    mediator_ = std::move(fresh);
}

ActionResult GameFacade::saveGame(const std::string& fileName) {
    try {
        const GameMemento memento = createMemento();
        GameSaver::save(memento, fileName);
        const std::string message = "сохранено в «" + fileName + "»: юнитов "
                                    + std::to_string(memento.unitsData().size()) + ", ход "
                                    + std::to_string(memento.gameProgressData().turnNumber) + ", crc32 "
                                    + SaveFormat::checksumToHex(memento.checksum());
        logger_.log(LogEvent(LogLevel::Info, "SAVE", message));
        return ActionResult::success(message);
    } catch (const std::exception& error) {
        // граница с файловой системой: любая ошибка — отказ команды, а не падение игры
        const std::string message = "«" + fileName + "»: " + error.what() + " — сохранение не выполнено";
        logger_.log(LogEvent(LogLevel::Error, "SAVE", message));
        return ActionResult::failure(message);
    }
}

ActionResult GameFacade::loadGame(const std::string& fileName) {
    try {
        // файл -> проверки -> снимок; мир пока не тронут
        const GameMemento memento = GameLoader::load(fileName);
        // снимок -> новый мир -> подмена; противоречие -> исключение, мир не тронут
        restore(memento);
        const std::string message = "загружено из «" + fileName + "»: юнитов "
                                    + std::to_string(memento.unitsData().size()) + ", ход "
                                    + std::to_string(memento.gameProgressData().turnNumber) + ", crc32 "
                                    + SaveFormat::checksumToHex(memento.checksum());
        logger_.log(LogEvent(LogLevel::Info, "LOAD", message));
        return ActionResult::success(message);
    } catch (const std::exception& error) {
        // файл недоверенный: что бы ни бросил любой слой — загрузка отменяется, игра продолжается
        const std::string message = "«" + fileName + "»: " + error.what() + " — загрузка отменена, мир не изменён";
        logger_.log(LogEvent(LogLevel::Error, "LOAD", message));
        return ActionResult::failure(message);
    }
}

// ===================== запросы =====================

ActionResult GameFacade::getStats(StatsSection section) const {
    const Base& base = mediator_->base();
    const TerrainMap& map = mediator_->map();
    std::vector<std::string> lines;

    switch (section) {
        case StatsSection::Summary: {
            int researched = 0;
            for (const TechnologyInfo& info : allTechnologies()) {
                researched += base.isResearched(info.technology) ? 1 : 0;
            }
            lines.push_back("ход " + std::to_string(mediator_->turn()));
            lines.push_back("база " + point(base.x(), base.y()) + "  hp " + std::to_string(base.health()) + "/"
                            + std::to_string(base.maxHealth()));
            lines.push_back("юнитов " + std::to_string(base.unitCount()) + "/" + std::to_string(base.maxUnits())
                            + "  зданий " + std::to_string(base.buildings().size())
                            + "  изучено " + std::to_string(researched) + "/"
                            + std::to_string(allTechnologies().size()));
            lines.push_back("ресурсы: свободно " + std::to_string(base.resources()) + ", всего "
                            + std::to_string(base.totalResources()));
            break;
        }
        case StatsSection::Units: {
            // const-поле: обход через ConstIterator из ЛР1
            for (const Unit& unit : mediator_->field()) {
                lines.push_back(unitLine(unit, map));
            }
            if (lines.empty()) {
                lines.push_back("юнитов нет");
            }
            break;
        }
        case StatsSection::Buildings: {
            for (const Building& building : base.buildings()) {
                lines.push_back("#" + std::to_string(building.id()) + " " + building.info().name + " "
                                + point(building.x(), building.y()) + "  склад " + std::to_string(building.stock()));
            }
            if (lines.empty()) {
                lines.push_back("зданий нет");
            }
            break;
        }
        case StatsSection::Resources: {
            lines.push_back("свободно " + std::to_string(base.resources()));
            for (const Building& building : base.buildings()) {
                lines.push_back("склад " + building.info().name + " #" + std::to_string(building.id()) + ": "
                                + std::to_string(building.stock()));
            }
            lines.push_back("всего " + std::to_string(base.totalResources()));
            break;
        }
        case StatsSection::Research: {
            for (const TechnologyInfo& info : allTechnologies()) {
                lines.push_back(std::string(base.isResearched(info.technology) ? "[x] " : "[ ] ") + info.id + " — "
                                + info.name + ", цена " + std::to_string(info.cost) + ", атака +"
                                + std::to_string(info.attackBonus) + ", броня +" + std::to_string(info.armorBonus));
            }
            lines.push_back("бонус юнитам сейчас: атака +" + std::to_string(base.upgradeAttack()) + ", броня +"
                            + std::to_string(base.upgradeArmor()));
            break;
        }
        case StatsSection::Objects: {
            for (int y = 0; y < map.height(); ++y) {
                for (int x = 0; x < map.width(); ++x) {
                    const NeutralObject* object = map.getNeutralObjectAt(x, y);
                    if (object) {
                        lines.push_back("#" + std::to_string(object->id()) + " " + object->name() + " " + point(x, y)
                                        + (object->isActive() ? "" : " (использован)"));
                    }
                }
            }
            if (lines.empty()) {
                lines.push_back("объектов нет");
            }
            break;
        }
    }
    return ActionResult::success(joinLines(lines));
}

ActionResult GameFacade::getUnitStats(int unitId) const {
    for (const Unit& unit : mediator_->field()) {
        if (unit.id() == unitId) {
            return ActionResult::success(unitLine(unit, mediator_->map()) + "  категория " + unit.getCategory()
                                         + "  скорость " + std::to_string(unit.speed()));
        }
    }
    return ActionResult::failure("нет юнита #" + std::to_string(unitId));
}

ActionResult GameFacade::help() const {
    std::vector<std::string> lines = {"команды:"};
    std::vector<std::string> usages;
    chain_->collectUsage(usages); // справку собирает сама цепочка — список команд не дублируется
    for (const std::string& usage : usages) {
        lines.push_back("  " + usage);
    }

    std::string units;
    for (const UnitTypeInfo& info : allUnitTypes()) {
        units += " " + info.id;
    }
    std::string buildings;
    for (const BuildingInfo& info : allBuildingTypes()) {
        buildings += " " + info.id + "(" + std::to_string(info.cost) + ")";
    }
    std::string technologies;
    for (const TechnologyInfo& info : allTechnologies()) {
        technologies += " " + info.id + "(" + std::to_string(info.cost) + ")";
    }
    lines.push_back("юниты:" + units);
    lines.push_back("здания:" + buildings);
    lines.push_back("технологии:" + technologies);
    return ActionResult::success(joinLines(lines));
}

bool GameFacade::placeObject(int x, int y, std::unique_ptr<NeutralObject> object) {
    return mediator_->placeObject(x, y, std::move(object));
}

const GameMediator& GameFacade::world() const {
    return *mediator_;
}
