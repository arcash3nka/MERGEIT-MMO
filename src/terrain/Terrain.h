#pragma once
#include <string>

class Unit;

// клетка ландшафта
// общий контракт и для настоящих клеток, и для прокси
class Terrain {
public:
    virtual ~Terrain() = default;

    // можно ли юниту встать на клетку
    // непроходимость — это именно false, а не множитель скорости 0
    virtual bool isPassable(const Unit& unit) const = 0;

    // множитель скорости юнита, который СТОИТ на клетке; нейтральный = 1.0, всегда > 0
    virtual double speedMultiplier(const Unit& unit) const = 0;

    // бонус к броне юнита, который стоит на клетке; всегда >= 0
    virtual int defenseBonus(const Unit& unit) const = 0;

    virtual std::string name() const = 0;
    virtual char symbol() const = 0; // как клетка выглядит в раскладке и на карте
};
