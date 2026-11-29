#pragma once
#include "attributes/Armor.h"

// атака: неизменяемая, задаётся один раз при создании
class Attack {
private:
    int value_;

public:
    explicit Attack(int unitAttack);

    // сколько урона пройдёт по цели; считает не атака, а броня цели (Armor::reduceDamage)
    int calculateDamage(const Armor& targetArmor) const;

    int attack() const; // получить значение атаки
};
