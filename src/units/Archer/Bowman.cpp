#include "units/Archer/Bowman.h"

namespace {
    // constexpr: константа, есть тип, известна при компиляции
    // namespace { } без имени: видно только внутри этого файла
    constexpr int kHealth = 100;
    constexpr int kArmor = 5;
    constexpr int kAttack = 30;
    constexpr int kSpeed = 2;
}

Bowman::Bowman(int unitX, int unitY)
    : Archer(kHealth, kArmor, kAttack, kSpeed, unitX, unitY) {}

bool Bowman::isHeavy() const {
    return false;
}

std::string Bowman::getType() const {
    return "Bowman";
}

// make_unique создаёт объект и сразу кладёт его в unique_ptr
// *this копируется копирующим конструктором: всё, кроме подписчиков (см. Unit(const Unit&))
std::unique_ptr<Unit> Bowman::clone() const {
    return std::make_unique<Bowman>(*this);
}
