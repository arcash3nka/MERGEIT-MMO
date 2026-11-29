#include "base/Base.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility> // std::move
#include "field/GameField.h"
#include "terrain/TerrainMap.h"

namespace {
    constexpr int kHealth = 500;
    constexpr int kDefenseLevel = 20;
    constexpr int kStartResources = 200;
    constexpr int kUnitCost = 50;
}

Base::Base(GameField& field, const TerrainMap& map, int x, int y, int maxUnits)
    : x_(x),
      y_(y),
      health_(kHealth),
      defenseLevel_(kDefenseLevel),
      resources_(kStartResources),
      maxUnits_(maxUnits),
      unitIds_(),
      field_(field),
      map_(map) {
    if (x < 0 || y < 0 || x >= field.width() || y >= field.height()) {
        throw std::out_of_range("Base::Base: base is out of field");
    }
    if (maxUnits <= 0) {
        throw std::invalid_argument("Base::Base: maxUnits <= 0");
    }
}

Base::~Base() {
    for (int id : unitIds_) {
        Unit* unit = field_.findById(id);
        if (unit) {
            unit->unsubscribe(this);
        }
    }
}

bool Base::createUnit(const UnitFactory& factory, UnitKind kind, int x, int y) {
    // 1. проверки самой базы — ещё ничего не создано
    if (unitCount() >= maxUnits_) {
        std::cout << "  [База] отказ: достигнут лимит " << maxUnits_ << " юнитов\n";
        return false;
    }
    if (resources_ < kUnitCost) {
        std::cout << "  [База] отказ: не хватает ресурсов (" << resources_ << " из " << kUnitCost << ")\n";
        return false;
    }
    if (x == x_ && y == y_) {
        std::cout << "  [База] отказ: клетка занята самой базой\n";
        return false;
    }
    // вне карты — исключение, как и в GameField: это ошибка вызывающего кода
    const Terrain& cell = map_.terrainAt(x, y);
    if (map_.getNeutralObjectAt(x, y)) {
        std::cout << "  [База] отказ: на клетке нейтральный объект\n";
        return false;
    }

    // 2. фабрика решает, какой класс создать (виртуальный вызов)
    std::unique_ptr<Unit> unit = factory.createUnit(kind, x, y);

    // 3. проходимость — через прокси клетки
    if (!cell.isPassable(*unit)) {
        std::cout << "  [База] отказ: " << unit->getType() << " не может стоять на клетке «"
                  << cell.name() << "»\n";
        return false; // unit удалится сам: unique_ptr выходит из области видимости
    }

    // 4. поле; указатель берём ДО std::move — после него unit пуст
    Unit* raw = unit.get();
    if (!field_.addUnit(std::move(unit))) {
        std::cout << "  [База] отказ: клетка занята или поле заполнено\n";
        return false; // юнит уничтожен внутри addUnit вместе с параметром
    }

    // 5. только теперь, когда поле владеет юнитом, меняем состояние базы
    raw->subscribe(this);
    unitIds_.insert(raw->id());
    resources_ -= kUnitCost;
    raw->notify(UnitEvent(UnitEventType::Created, raw->id()));
    return true;
}

bool Base::removeUnit(int unitId) {
    Unit* unit = field_.findById(unitId);
    if (!unit) {
        unitIds_.erase(unitId);
        return false;
    }

    unit->unsubscribe(this);
    // если юнит погиб, его уже сняли с учёта в onUnitEvent — erase вернёт 0, лимит второй раз не освобождаем
    if (unitIds_.erase(unitId) == 1) {
        std::cout << "  [База] юнит #" << unitId << " снят с учёта ("
                  << unitCount() << "/" << maxUnits_ << ")\n";
    }

    // после removeUnit указатель unit висячий — больше его не трогаем
    int x = unit->x();
    int y = unit->y();
    field_.removeUnit(x, y);
    return true;
}

void Base::onUnitEvent(const UnitEvent& event) {
    switch (event.type()) {
        case UnitEventType::Created: {
            std::cout << "  [База] событие #" << event.timestamp() << " Created: юнит #"
                      << event.unitId() << " (" << unitCount() << "/" << maxUnits_ << ")\n";
            break;
        }
        case UnitEventType::Damaged: {
            std::cout << "  [База] событие #" << event.timestamp() << " Damaged: юнит #"
                      << event.unitId() << " потерял " << event.damage() << " hp\n";
            break;
        }
        case UnitEventType::Destroyed: {
            // erase вернёт 1 только в первый раз: лимит освобождается ровно один раз
            if (unitIds_.erase(event.unitId()) == 1) {
                std::cout << "  [База] событие #" << event.timestamp() << " Destroyed: юнит #"
                          << event.unitId() << " погиб, место освободилось ("
                          << unitCount() << "/" << maxUnits_ << ")\n";
                // отписка прямо в колбэке безопасна: notify обходит копию списка
                Unit* unit = field_.findById(event.unitId());
                if (unit) {
                    unit->unsubscribe(this);
                }
            }
            break;
        }
    }
}

void Base::addResources(int amount) {
    if (amount < 0) {
        throw std::invalid_argument("Base::addResources: amount < 0");
    }
    resources_ += amount;
}

int Base::x() const {
    return x_;
}

int Base::y() const {
    return y_;
}

int Base::unitCount() const {
    return static_cast<int>(unitIds_.size());
}

int Base::maxUnits() const {
    return maxUnits_;
}

int Base::resources() const {
    return resources_;
}

int Base::health() const {
    return health_.currentHealth();
}

int Base::maxHealth() const {
    return health_.maxHealth();
}

int Base::defenseLevel() const {
    return defenseLevel_;
}

bool Base::hasUnit(int unitId) const {
    return unitIds_.count(unitId) == 1;
}

int Base::unitCost() {
    return kUnitCost;
}
