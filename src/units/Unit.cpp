#include "units/Unit.h"
#include <algorithm> // std::find, std::remove
#include <ostream>
#include <stdexcept>

int Unit::nextId_ = 1;

Unit::Unit(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY)
    : id_(nextId_++),
      health_(unitHealth),
      armor_(unitArmor),
      attack_(unitAttack),
      speed_(unitSpeed),
      attackBonus_(0),
      armorBonus_(0),
      upgradeAttack_(0),
      upgradeArmor_(0),
      x_(unitX),
      y_(unitY),
      observers_() {
    if (unitSpeed <= 0) {
        throw std::invalid_argument("Unit::Unit: speed <= 0");
    }
    if (unitX < 0 || unitY < 0) {
        throw std::invalid_argument("Unit::Unit: x, y < 0");
    }
}

// копируем всё, кроме observers_: у копии подписчиков нет
// IObservable() явно — у базового класса нет данных, но так видно, что мы о нём не забыли
Unit::Unit(const Unit& other)
    : IObservable(),
      id_(other.id_),
      health_(other.health_),
      armor_(other.armor_),
      attack_(other.attack_),
      speed_(other.speed_),
      attackBonus_(other.attackBonus_),
      armorBonus_(other.armorBonus_),
      upgradeAttack_(other.upgradeAttack_),
      upgradeArmor_(other.upgradeArmor_),
      x_(other.x_),
      y_(other.y_),
      observers_() {}

void Unit::takeDamage(int damage) {
    if (damage < 0) {
        throw std::invalid_argument("Unit::takeDamage: damage < 0");
    }
    // мёртвый урона не получает и событий не шлёт: Destroyed уходит ровно один раз
    if (!isAlive()) {
        return;
    }

    int before = health_.currentHealth();
    health_.decrease(damage);
    notify(UnitEvent(UnitEventType::Damaged, *this, before - health_.currentHealth()));

    // переход «жив -> мёртв» случается только здесь и только один раз
    if (!isAlive()) {
        notify(UnitEvent(UnitEventType::Destroyed, *this));
    }
}

bool Unit::heal(int amount) {
    if (!isAlive()) {
        return false;
    }
    int before = health_.currentHealth();
    health_.increase(amount);
    // событие — только если здоровье правда выросло: «вылечил полностью здорового» не журналируем
    int healed = health_.currentHealth() - before;
    if (healed > 0) {
        notify(UnitEvent(UnitEventType::Healed, *this, healed));
    }
    return true;
}

bool Unit::attack(Unit& target, int targetBonus) {
    if (targetBonus < 0) {
        throw std::invalid_argument("Unit::attack: targetBonus < 0");
    }
    // this — адрес текущего юнита, &target — адрес цели
    // совпали — это один и тот же объект: себя не бьём
    if (this == &target) {
        return false;
    }
    if (!isAlive() || !target.isAlive()) {
        return false;
    }

    // формула урона одна — Armor::reduceDamage: max(0, атака - броня)
    // здесь только собираем итоговые значения: атака с баффом, броня цели с баффом и бонусом клетки
    Armor targetArmor(target.armor() + targetBonus);
    int damage = Attack(attackPower()).calculateDamage(targetArmor);
    notify(UnitEvent(UnitEventType::Attacked, *this, damage, &target));
    target.takeDamage(damage);

    return true;
}

void Unit::move(int newX, int newY) {
    if (newX < 0 || newY < 0) {
        throw std::invalid_argument("Unit::move: negative coordinates");
    }

    x_ = newX;
    y_ = newY;
    notify(UnitEvent(UnitEventType::Moved, *this));
}

void Unit::setAttackBonus(int bonus) {
    if (bonus < 0) {
        throw std::invalid_argument("Unit::setAttackBonus: bonus < 0");
    }
    attackBonus_ = bonus;
}

void Unit::setArmorBonus(int bonus) {
    if (bonus < 0) {
        throw std::invalid_argument("Unit::setArmorBonus: bonus < 0");
    }
    armorBonus_ = bonus;
}

void Unit::setUpgradeBonus(int attack, int armor) {
    if (attack < 0 || armor < 0) {
        throw std::invalid_argument("Unit::setUpgradeBonus: bonus < 0");
    }

    upgradeAttack_ = attack;
    upgradeArmor_ = armor;
}

void Unit::restore(const RestoreKey&, int id, int health) {
    if (id <= 0) {
        throw std::invalid_argument("Unit::restore: id <= 0");
    }
    if (health <= 0 || health > health_.maxHealth()) {
        throw std::invalid_argument("Unit::restore: health out of range");
    }
    // на поле юнита подписывают сразу: подписчики есть — значит, юнит уже живёт в мире, и менять ID поздно
    if (!observers_.empty()) {
        throw std::logic_error("Unit::restore: unit already has observers");
    }

    if (id_ + 1 == nextId_) {
        nextId_ = id_;
    }
    id_ = id;

    health_ = Health(health_.maxHealth());
    health_.decrease(health_.maxHealth() - health);

    reserveIds(id + 1);
}

int Unit::nextId() {
    return nextId_;
}

void Unit::reserveIds(int next) {
    if (next > nextId_) {
        nextId_ = next;
    }
}

bool Unit::isAlive() const {
    return !health_.isZero();
}

int Unit::id() const {
    return id_;
}

int Unit::health() const {
    return health_.currentHealth();
}

int Unit::maxHealth() const {
    return health_.maxHealth();
}

int Unit::armor() const {
    return armor_.armor() + armorBonus_ + upgradeArmor_;
}

int Unit::attackPower() const {
    return attack_.attack() + attackBonus_ + upgradeAttack_;
}

int Unit::armorBonus() const {
    return armorBonus_;
}

int Unit::attackBonus() const {
    return attackBonus_;
}

int Unit::upgradeAttack() const {
    return upgradeAttack_;
}

int Unit::upgradeArmor() const {
    return upgradeArmor_;
}

int Unit::speed() const {
    return speed_;
}

int Unit::x() const {
    return x_;
}

int Unit::y() const {
    return y_;
}

std::string Unit::getCategory() const {
    switch (category()) {
        case UnitCategory::Infantry: {
            return "Infantry";
        }
        case UnitCategory::Archer: {
            return "Archer";
        }
        case UnitCategory::Cavalry: {
            return "Cavalry";
        }
    }

    throw std::logic_error("Unit::getCategory: unknown UnitCategory");
}

// ===================== IObservable =====================
void Unit::subscribe(IObserver* observer) {
    if (!observer) {
        return;
    }
    // повторная подписка дала бы двойные уведомления
    if (std::find(observers_.begin(), observers_.end(), observer) != observers_.end()) {
        return;
    }
    observers_.push_back(observer);
}

void Unit::unsubscribe(IObserver* observer) {
    // remove сдвигает лишние элементы в конец, erase их отрезает
    observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
}

void Unit::notify(const UnitEvent& event) {
    // обходим КОПИЮ списка: наблюдатель может отписаться прямо в onUnitEvent,
    // а менять вектор во время его обхода нельзя
    // итератораторам бб
    std::vector<IObserver*> copy = observers_;
    for (IObserver* observer : copy) {
        observer->onUnitEvent(event); // виртуальный вызов: конкретный наблюдатель решает сам
    }
}

std::ostream& operator<<(std::ostream& out, const Unit& unit) {
    out << unit.getType() << " (ID=" << unit.id() << ")";
    return out;
}
