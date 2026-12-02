#include "game/GameMediator.h"
#include <algorithm> // std::max
#include <cmath>     // std::floor
#include <cstdlib>   // std::abs
#include <iostream>
#include <stdexcept>
#include <utility>   // std::move
#include "neutral/strategies/HealStrategy.h"

namespace {
    constexpr int kHealAmount = 25; // сколько hp восстанавливает команда heal

    // размер поля берём из раскладки; пустая раскладка даст 0, и GameField сам бросит исключение
    int layoutWidth(const std::vector<std::string>& layout) {
        return layout.empty() ? 0 : static_cast<int>(layout[0].size());
    }

    int layoutHeight(const std::vector<std::string>& layout) {
        return static_cast<int>(layout.size());
    }

    // манхэттенское расстояние — как у хода: по горизонтали + по вертикали
    int distance(Cell a, Cell b) {
        return std::abs(a.x - b.x) + std::abs(a.y - b.y);
    }

    std::string point(Cell cell) {
        return "(" + std::to_string(cell.x) + ", " + std::to_string(cell.y) + ")";
    }

    std::string unitName(const Unit& unit) {
        return unit.getType() + " #" + std::to_string(unit.id());
    }
}

GameMediator::GameMediator(const std::vector<std::string>& layout, int baseX, int baseY, int baseMaxUnits)
    : field_(layoutWidth(layout), layoutHeight(layout), layoutWidth(layout) * layoutHeight(layout)),
      map_(layout),
      base_(field_, map_, baseX, baseY, baseMaxUnits),
      infantryFactory_(),
      archerFactory_(),
      cavalryFactory_() {}

// ===================== ЛР2: действия по координатам =====================

bool GameMediator::spawnUnit(const UnitFactory& factory, UnitKind kind, int x, int y) {
    return base_.createUnit(factory, kind, x, y);
}

bool GameMediator::placeObject(int x, int y, std::unique_ptr<NeutralObject> object) {
    if (base_.occupies(x, y)) {
        return false;
    }
    if (field_.getUnit(x, y)) {
        return false;
    }
    return map_.placeObject(x, y, std::move(object));
}

bool GameMediator::moveUnit(int fromX, int fromY, int toX, int toY) {
    Unit* unit = field_.getUnit(fromX, fromY); // вне поля — std::out_of_range
    if (!unit) {
        std::cout << "  Ход: в (" << fromX << ", " << fromY << ") нет юнита\n";
        return false;
    }
    const Terrain& target = map_.terrainAt(toX, toY); // вне карты — std::out_of_range

    if (base_.occupies(toX, toY)) {
        std::cout << "  Ход: клетка занята базой или зданием\n";
        return false;
    }

    // скорость считается от базовой скорости и ТЕКУЩЕЙ клетки — каждый раз заново, ничего не копится
    double multiplier = map_.terrainAt(fromX, fromY).speedMultiplier(*unit);
    int speed = std::max(1, static_cast<int>(std::floor(unit->speed() * multiplier)));
    int distance = std::abs(toX - fromX) + std::abs(toY - fromY);
    if (distance == 0) {
        std::cout << "  Ход: юнит уже стоит в этой клетке\n";
        return false;
    }
    if (distance > speed) {
        std::cout << "  Ход: " << unit->getType() << " проходит " << speed
                  << " кл., а до цели " << distance << " — отказ\n";
        return false;
    }

    if (!target.isPassable(*unit)) {
        return false; // прокси уже написал причину
    }
    if (!field_.moveUnit(fromX, fromY, toX, toY)) {
        std::cout << "  Ход: клетка (" << toX << ", " << toY << ") занята\n";
        return false;
    }
    std::cout << "  Ход: " << unit->getType() << " (" << fromX << ", " << fromY << ") -> ("
              << toX << ", " << toY << ")\n";

    // объект срабатывает, когда юнит закончил ход на его клетке
    NeutralObject* object = map_.getNeutralObjectAt(toX, toY);
    if (object) {
        std::cout << "  На клетке: " << object->name() << "\n";
        // полиморфизм: interact конкретного объекта
        if (object->interact(*unit, base_)) {
            std::cout << "  " << object->name() << " -> " << unit->getType() << ": "
                      << object->effect() << "\n";
        } else {
            std::cout << "  Объект «" << object->name() << "» уже использован — ничего не произошло\n";
        }
    }

    removeDeadUnits(); // вдруг ловушка убила
    return true;
}

bool GameMediator::attack(int attackerX, int attackerY, int targetX, int targetY) {
    Unit* attacker = field_.getUnit(attackerX, attackerY);
    Unit* target = field_.getUnit(targetX, targetY);
    if (!attacker || !target) {
        std::cout << "  Атака: в одной из клеток нет юнита\n";
        return false;
    }

    int bonus = map_.terrainAt(targetX, targetY).defenseBonus(*target);
    int before = target->health();
    if (!attacker->attack(*target, bonus)) {
        std::cout << "  Атака отклонена: кто-то мёртв или цель — он сам\n";
        return false;
    }
    std::cout << "  Атака: " << attacker->getType() << " -> " << target->getType() << ": "
              << before << " -> " << target->health() << " hp\n";

    removeDeadUnits();
    return true;
}

void GameMediator::removeDeadUnits() {
    // сначала собираем ID, потом удаляем: поле не меняется прямо во время обхода
    std::vector<int> dead;
    for (const Unit& unit : field_) {
        if (!unit.isAlive()) {
            dead.push_back(unit.id());
        }
    }
    for (int id : dead) {
        std::cout << "  Убираем погибшего юнита #" << id << " с поля\n";
        base_.removeUnit(id);
    }
}

// ===================== вспомогательное =====================

const UnitFactory& GameMediator::factoryFor(UnitCategory category) const {
    switch (category) {
        case UnitCategory::Infantry: {
            return infantryFactory_;
        }
        case UnitCategory::Archer: {
            return archerFactory_;
        }
        case UnitCategory::Cavalry: {
            return cavalryFactory_;
        }
    }
    throw std::logic_error("GameMediator::factoryFor: unknown UnitCategory");
}

bool GameMediator::inBounds(Cell cell) const {
    return cell.x >= 0 && cell.y >= 0 && cell.x < field_.width() && cell.y < field_.height();
}

bool GameMediator::isFree(Cell cell) const {
    return inBounds(cell)
        && !base_.occupies(cell.x, cell.y)
        && !field_.getUnit(cell.x, cell.y)
        && !map_.getNeutralObjectAt(cell.x, cell.y);
}

std::optional<Cell> GameMediator::findObjectCell(int objectId) const {
    // объектов на карте немного, а карта маленькая: простой обход всех клеток
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            const NeutralObject* object = map_.getNeutralObjectAt(x, y);
            if (object && object->id() == objectId) {
                return Cell{x, y};
            }
        }
    }
    return std::nullopt;
}

// ===================== ЛР3: действия игрока по ID =====================

ActionResult GameMediator::createUnit(UnitType type, Cell cell) {
    if (!inBounds(cell)) {
        return ActionResult::failure("клетка " + point(cell) + " вне карты");
    }
    const UnitTypeInfo& info = unitTypeInfo(type);
    // старая фабрика + старый путь базы: лимит, ресурсы, клетка, Proxy, Observer
    if (!base_.createUnit(factoryFor(info.category), info.kind, cell.x, cell.y)) {
        return ActionResult::failure("юнит не создан");
    }
    const Unit* unit = field_.getUnit(cell.x, cell.y);
    return ActionResult::success("создан " + unitName(*unit) + " в " + point(cell));
}

ActionResult GameMediator::moveUnitById(int unitId, Cell to) {
    Unit* unit = field_.findById(unitId);
    if (!unit) {
        return ActionResult::failure("нет юнита #" + std::to_string(unitId));
    }
    if (!inBounds(to)) {
        return ActionResult::failure("клетка " + point(to) + " вне карты");
    }
    Cell from{unit->x(), unit->y()};
    // скорость, ландшафт, занятость и объекты — прежний ход ЛР2
    if (!moveUnit(from.x, from.y, to.x, to.y)) {
        return ActionResult::failure("ход отклонён, юнит #" + std::to_string(unitId) + " остался в " + point(from));
    }
    // после хода юнит мог погибнуть на ловушке — тогда его уже убрали с поля
    if (!field_.findById(unitId)) {
        return ActionResult::success("юнит #" + std::to_string(unitId) + " погиб на клетке " + point(to));
    }
    return ActionResult::success("юнит #" + std::to_string(unitId) + ": " + point(from) + " -> " + point(to));
}

ActionResult GameMediator::attackById(int attackerId, int targetId) {
    if (attackerId == targetId) {
        return ActionResult::failure("юнит не может атаковать сам себя");
    }
    Unit* attacker = field_.findById(attackerId);
    if (!attacker) {
        return ActionResult::failure("нет юнита #" + std::to_string(attackerId));
    }
    Unit* target = field_.findById(targetId);
    if (!target) {
        return ActionResult::failure("нет юнита #" + std::to_string(targetId));
    }
    // одна формула урона — внутри Unit::attack (Armor::reduceDamage); бонус клетки цели — через Proxy
    if (!attack(attacker->x(), attacker->y(), target->x(), target->y())) {
        return ActionResult::failure("атака отклонена");
    }
    // target мог погибнуть и быть удалён с поля — указатель больше не трогаем, ищем заново
    const Unit* after = field_.findById(targetId);
    if (!after) {
        return ActionResult::success("юнит #" + std::to_string(targetId) + " погиб");
    }
    return ActionResult::success("у юнита #" + std::to_string(targetId) + " осталось "
                                 + std::to_string(after->health()) + " hp");
}

ActionResult GameMediator::collectResource(int unitId, int objectId) {
    Unit* unit = field_.findById(unitId);
    if (!unit) {
        return ActionResult::failure("нет юнита #" + std::to_string(unitId));
    }
    std::optional<Cell> where = findObjectCell(objectId);
    if (!where) {
        return ActionResult::failure("нет объекта #" + std::to_string(objectId));
    }
    NeutralObject* object = map_.getNeutralObjectAt(where->x, where->y);
    if (!object->givesResources()) {
        return ActionResult::failure("с объекта «" + object->name() + "» ресурсы не собрать");
    }
    if (distance(Cell{unit->x(), unit->y()}, *where) > 1) {
        return ActionResult::failure("юнит #" + std::to_string(unitId) + " должен стоять рядом с объектом "
                                     + point(*where));
    }

    int before = base_.resources();
    // эффект считает стратегия объекта (ResourceStrategy); повторно сундук не срабатывает
    if (!object->interact(*unit, base_)) {
        return ActionResult::failure("«" + object->name() + "» #" + std::to_string(objectId) + " уже пуст");
    }
    return ActionResult::success("собрано +" + std::to_string(base_.resources() - before)
                                 + " ресурсов, у базы " + std::to_string(base_.resources()));
}

ActionResult GameMediator::heal(int healerId, int targetId) {
    if (healerId == targetId) {
        return ActionResult::failure("юнит не может лечить сам себя");
    }
    Unit* healer = field_.findById(healerId);
    if (!healer) {
        return ActionResult::failure("нет юнита #" + std::to_string(healerId));
    }
    Unit* target = field_.findById(targetId);
    if (!target) {
        return ActionResult::failure("нет юнита #" + std::to_string(targetId));
    }
    if (distance(Cell{healer->x(), healer->y()}, Cell{target->x(), target->y()}) > 1) {
        return ActionResult::failure("лечить можно только соседа");
    }
    if (target->health() == target->maxHealth()) {
        return ActionResult::failure("юнит #" + std::to_string(targetId) + " полностью здоров");
    }

    int before = target->health();
    // та же стратегия, что у источника энергии; максимум hp держит Health
    HealStrategy(kHealAmount).apply(*target, base_);
    return ActionResult::success(unitName(*healer) + " вылечил " + unitName(*target) + ": "
                                 + std::to_string(before) + " -> " + std::to_string(target->health()) + " hp");
}

ActionResult GameMediator::buildBuilding(BuildingType type, Cell cell) {
    if (!inBounds(cell)) {
        return ActionResult::failure("клетка " + point(cell) + " вне карты");
    }
    std::optional<int> id = base_.build(type, cell.x, cell.y);
    if (!id) {
        return ActionResult::failure("здание не построено");
    }
    return ActionResult::success("построено: " + buildingInfo(type).name + " #" + std::to_string(*id)
                                 + " в " + point(cell));
}

ActionResult GameMediator::research(Technology technology) {
    if (!base_.research(technology)) {
        return ActionResult::failure("исследование не выполнено");
    }
    return ActionResult::success("изучено: " + technologyInfo(technology).name);
}

ActionResult GameMediator::distributeResources(int buildingId, int amount) {
    if (!base_.distribute(buildingId, amount)) {
        return ActionResult::failure("ресурсы не распределены");
    }
    return ActionResult::success("зданию #" + std::to_string(buildingId) + " выделено " + std::to_string(amount));
}

ActionResult GameMediator::produceUnit(UnitType type, int buildingId, std::optional<Cell> at) {
    const Building* building = base_.findBuilding(buildingId);
    if (!building) {
        return ActionResult::failure("нет здания #" + std::to_string(buildingId));
    }
    const UnitTypeInfo& info = unitTypeInfo(type);
    if (!building->canProduce(info.category)) {
        return ActionResult::failure("«" + building->info().name + "» не производит " + info.id);
    }

    // клетка выхода — соседняя со зданием
    Cell door{building->x(), building->y()};
    Cell cell{0, 0};
    if (at) {
        if (!inBounds(*at)) {
            return ActionResult::failure("клетка " + point(*at) + " вне карты");
        }
        if (distance(*at, door) != 1) {
            return ActionResult::failure("клетка " + point(*at) + " не рядом со зданием " + point(door));
        }
        cell = *at;
    } else {
        // первая свободная из четырёх соседних; проходимость для вида проверит база через Proxy
        const Cell neighbours[] = {
            {door.x + 1, door.y}, {door.x, door.y + 1}, {door.x - 1, door.y}, {door.x, door.y - 1}};
        bool found = false;
        for (Cell candidate : neighbours) {
            if (isFree(candidate)) {
                cell = candidate;
                found = true;
                break;
            }
        }
        if (!found) {
            return ActionResult::failure("вокруг здания #" + std::to_string(buildingId) + " нет свободной клетки");
        }
    }

    if (!base_.produceUnit(buildingId, factoryFor(info.category), info.kind, cell.x, cell.y)) {
        return ActionResult::failure("юнит не произведён (клетку можно указать: produce " + info.id + " in "
                                     + std::to_string(buildingId) + " at x,y)");
    }
    const Unit* unit = field_.getUnit(cell.x, cell.y);
    return ActionResult::success("произведён " + unitName(*unit) + " в " + point(cell));
}

// ===================== чтение =====================

const GameField& GameMediator::field() const {
    return field_;
}

const TerrainMap& GameMediator::map() const {
    return map_;
}

const Base& GameMediator::base() const {
    return base_;
}

Unit* GameMediator::unitAt(int x, int y) {
    return field_.getUnit(x, y);
}
