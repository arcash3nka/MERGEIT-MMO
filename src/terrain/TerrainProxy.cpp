#include "terrain/TerrainProxy.h"
#include <sstream>   // std::ostringstream
#include <stdexcept>
#include "units/Unit.h"
#include "util/ToString.h"

TerrainProxy::TerrainProxy(const Terrain& real, ILogger& logger) : real_(real), logger_(logger) {}

bool TerrainProxy::isPassable(const Unit& unit) const {
    // 1. проверка самого прокси: мёртвый никуда не ходит
    if (!unit.isAlive()) {
        logger_.log(LogEvent(LogLevel::Warning, "ENV",
                             real_.name() + ": " + toString(unit) + " мёртв — проход запрещён"));
        return false;
    }

    // 2. расчёт делает настоящая клетка (виртуальный вызов: Plain / Forest / Swamp)
    bool passable = real_.isPassable(unit);
    if (!passable) {
        logger_.log(LogEvent(LogLevel::Warning, "ENV", real_.name() + ": проход для " + toString(unit) + " запрещён"));
    }
    return passable;
}

double TerrainProxy::speedMultiplier(const Unit& unit) const {
    double multiplier = real_.speedMultiplier(unit);

    // контракт: непроходимость выражается через isPassable, а не нулевой скоростью
    if (multiplier <= 0.0) {
        throw std::logic_error("TerrainProxy::speedMultiplier: multiplier must be > 0");
    }

    if (multiplier != 1.0) {
        std::ostringstream text;
        text << real_.name() << ": скорость " << unit << " x" << multiplier;
        logger_.log(LogEvent(LogLevel::Info, "ENV", text.str()));
    }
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

    if (bonus > 0) {
        logger_.log(LogEvent(LogLevel::Info, "ENV",
                             real_.name() + ": защита " + toString(unit) + " +" + std::to_string(bonus)));
    }
    return bonus;
}

// имя и символ нужны для вывода карты — их не проверяем и не журналируем
std::string TerrainProxy::name() const {
    return real_.name();
}

char TerrainProxy::symbol() const {
    return real_.symbol();
}
