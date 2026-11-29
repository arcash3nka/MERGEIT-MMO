#pragma once
#include <string>

// объявление без #include: Terrain только принимает юнита по ссылке,
// устройство Unit ему не нужно — заголовок подключается в .cpp конкретных клеток
class Unit;

// клетка ландшафта (паттерн «Заместитель»: роль Subject)
// общий контракт и для настоящих клеток, и для прокси
// только .h: все методы либо = default, либо = 0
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
