#include "terrain/TerrainProxy.h"
#include <iostream>
#include <stdexcept>
#include "units/Unit.h"

TerrainProxy::TerrainProxy(const Terrain& real) : real_(real) {}

bool TerrainProxy::isPassable(const Unit& unit) const {
    // 1. проверка самого прокси: мёртвый никуда не ходит
    if (!unit.isAlive()) {
        std::cout << "  [Proxy] " << real_.name() << ": " << unit.getType()
                  << " мёртв — проход запрещён\n";
        return false;
    }

    // 2. расчёт делает настоящая клетка (виртуальный вызов: Plain / Forest / Swamp)
    bool passable = real_.isPassable(unit);
    std::cout << "  [Proxy] " << real_.name() << ": " << unit.getType()
              << (passable ? " — проход разрешён\n" : " — проход запрещён\n");
    return passable;
}

double TerrainProxy::speedMultiplier(const Unit& unit) const {
    double multiplier = real_.speedMultiplier(unit);

    // контракт: непроходимость выражается через isPassable, а не нулевой скоростью
    if (multiplier <= 0.0) {
        throw std::logic_error("TerrainProxy::speedMultiplier: multiplier must be > 0");
    }

    std::cout << "  [Proxy] " << real_.name() << ": скорость " << unit.getType()
              << " x" << multiplier << "\n";
    return multiplier;
}

int TerrainProxy::defenseBonus(const Unit& unit) const {
    if (!unit.isAlive()) {
        return 0;
    }

    int bonus = real_.defenseBonus(unit);
    if (bonus < 0) {
        throw std::logic_error("TerrainProxy::defenseBonus: bonus must be >= 0");
    }

    std::cout << "  [Proxy] " << real_.name() << ": защита " << unit.getType()
              << " +" << bonus << "\n";
    return bonus;
}

// имя и символ нужны для вывода карты — их не проверяем и не логируем
std::string TerrainProxy::name() const {
    return real_.name();
}

char TerrainProxy::symbol() const {
    return real_.symbol();
}
