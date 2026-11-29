#pragma once
#include "terrain/Terrain.h"

// равнина: всем можно, скорость x1, без бонуса защиты
// настоящая клетка (роль RealSubject): только правила, без проверок и логов
class Plain : public Terrain {
public:
    bool isPassable(const Unit& unit) const override;
    double speedMultiplier(const Unit& unit) const override;
    int defenseBonus(const Unit& unit) const override;
    std::string name() const override;
    char symbol() const override;
};
