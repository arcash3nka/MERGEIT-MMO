#include "game/GameFacade.h"
#include <cctype>  // std::tolower
#include <sstream> // std::istringstream — разбить строку на слова
#include <utility> // std::move
#include "handlers/BaseHandlers.h"
#include "handlers/CommandError.h"
#include "handlers/InfoHandlers.h"
#include "handlers/UnitHandlers.h"
#include "neutral/NeutralObject.h"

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
    : mediator_(layout, baseX, baseY, baseMaxUnits), chain_(buildChain()) {}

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
        .setNext(std::make_unique<HelpHandler>());
    return first;
}

ActionResult GameFacade::processInput(const std::string& input) {
    Words words = splitWords(input);
    if (words.empty()) {
        return ActionResult::failure("пустая команда — help покажет список");
    }

    std::unique_ptr<Command> command;
    try {
        command = chain_->handle(words);
    } catch (const CommandError& error) {
        // команда узнана, но аргументы неверные: объекта команды нет — выполнять нечего
        return ActionResult::failure(error.what());
    }
    if (!command) {
        return ActionResult::failure("неизвестная команда «" + words[0] + "» — help покажет список");
    }
    return command->execute(*this); // команда вызовет один из прикладных методов ниже
}

// ===================== прикладные операции: делегирование посреднику =====================

ActionResult GameFacade::createUnit(UnitType type, Cell cell) {
    return mediator_.createUnit(type, cell);
}

ActionResult GameFacade::moveUnit(int unitId, Cell to) {
    return mediator_.moveUnitById(unitId, to);
}

ActionResult GameFacade::attack(int attackerId, int targetId) {
    return mediator_.attackById(attackerId, targetId);
}

ActionResult GameFacade::collectResource(int unitId, int objectId) {
    return mediator_.collectResource(unitId, objectId);
}

ActionResult GameFacade::heal(int healerId, int targetId) {
    return mediator_.heal(healerId, targetId);
}

ActionResult GameFacade::buildBuilding(BuildingType type, Cell cell) {
    return mediator_.buildBuilding(type, cell);
}

ActionResult GameFacade::research(Technology technology) {
    return mediator_.research(technology);
}

ActionResult GameFacade::distributeResources(int buildingId, int amount) {
    return mediator_.distributeResources(buildingId, amount);
}

ActionResult GameFacade::produceUnit(UnitType type, int buildingId, std::optional<Cell> at) {
    return mediator_.produceUnit(type, buildingId, at);
}

// ===================== запросы =====================

ActionResult GameFacade::getStats(StatsSection section) const {
    const Base& base = mediator_.base();
    const TerrainMap& map = mediator_.map();
    std::vector<std::string> lines;

    switch (section) {
        case StatsSection::Summary: {
            int researched = 0;
            for (const TechnologyInfo& info : allTechnologies()) {
                researched += base.isResearched(info.technology) ? 1 : 0;
            }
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
            for (const Unit& unit : mediator_.field()) {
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
    for (const Unit& unit : mediator_.field()) {
        if (unit.id() == unitId) {
            return ActionResult::success(unitLine(unit, mediator_.map()) + "  категория " + unit.getCategory()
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
    return mediator_.placeObject(x, y, std::move(object));
}

const GameMediator& GameFacade::world() const {
    return mediator_;
}
