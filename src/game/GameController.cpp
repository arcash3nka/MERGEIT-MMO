#include "game/GameController.h"
#include <algorithm> // std::max
#include <cmath>     // std::floor
#include <cstdlib>   // std::abs
#include <iostream>
#include <utility>   // std::move

namespace {
    // размер поля берём из раскладки; пустая раскладка даст 0, и GameField сам бросит исключение
    int layoutWidth(const std::vector<std::string>& layout) {
        return layout.empty() ? 0 : static_cast<int>(layout[0].size());
    }

    int layoutHeight(const std::vector<std::string>& layout) {
        return static_cast<int>(layout.size());
    }
}

GameController::GameController(const std::vector<std::string>& layout, int baseX, int baseY, int baseMaxUnits)
    : field_(layoutWidth(layout), layoutHeight(layout), layoutWidth(layout) * layoutHeight(layout)),
      map_(layout),
      base_(field_, map_, baseX, baseY, baseMaxUnits) {}

bool GameController::spawnUnit(const UnitFactory& factory, UnitKind kind, int x, int y) {
    return base_.createUnit(factory, kind, x, y);
}

bool GameController::placeObject(int x, int y, std::unique_ptr<NeutralObject> object) {
    if (x == base_.x() && y == base_.y()) {
        return false;
    }
    if (field_.getUnit(x, y)) {
        return false;
    }
    return map_.placeObject(x, y, std::move(object));
}

bool GameController::moveUnit(int fromX, int fromY, int toX, int toY) {
    Unit* unit = field_.getUnit(fromX, fromY); // вне поля — std::out_of_range
    if (!unit) {
        std::cout << "  Ход: в (" << fromX << ", " << fromY << ") нет юнита\n";
        return false;
    }
    const Terrain& target = map_.terrainAt(toX, toY); // вне карты — std::out_of_range

    if (toX == base_.x() && toY == base_.y()) {
        std::cout << "  Ход: на клетку базы встать нельзя\n";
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

bool GameController::attack(int attackerX, int attackerY, int targetX, int targetY) {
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

void GameController::removeDeadUnits() {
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

const GameField& GameController::field() const {
    return field_;
}

const TerrainMap& GameController::map() const {
    return map_;
}

const Base& GameController::base() const {
    return base_;
}

Unit* GameController::unitAt(int x, int y) {
    return field_.getUnit(x, y);
}
