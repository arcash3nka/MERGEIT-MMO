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
      buildings_(),
      nextBuildingId_(1),
      researched_(),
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

bool Base::placeUnit(const UnitFactory& factory, UnitKind kind, int x, int y) {
    // 1. проверки самой базы — ещё ничего не создано
    if (unitCount() >= maxUnits_) {
        std::cout << "  [База] отказ: достигнут лимит " << maxUnits_ << " юнитов\n";
        return false;
    }
    if (occupies(x, y)) {
        std::cout << "  [База] отказ: клетка занята базой или зданием\n";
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
    raw->setUpgradeBonus(upgradeAttack(), upgradeArmor()); // новый юнит сразу с изученными технологиями
    raw->notify(UnitEvent(UnitEventType::Created, raw->id()));
    return true;
}

bool Base::createUnit(const UnitFactory& factory, UnitKind kind, int x, int y) {
    // деньги проверяем ДО размещения, списываем ПОСЛЕ: при любом отказе ресурсы целы
    if (resources_ < kUnitCost) {
        std::cout << "  [База] отказ: не хватает ресурсов (" << resources_ << " из " << kUnitCost << ")\n";
        return false;
    }
    if (!placeUnit(factory, kind, x, y)) {
        return false;
    }
    resources_ -= kUnitCost;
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

std::optional<int> Base::build(BuildingType type, int x, int y) {
    const BuildingInfo& info = buildingInfo(type);

    map_.terrainAt(x, y);
    if (occupies(x, y)) {
        std::cout << "  [База] отказ: клетка занята базой или зданием\n";
        return std::nullopt;
    }
    if (field_.getUnit(x, y)) {
        std::cout << "  [База] отказ: на клетке стоит юнит\n";
        return std::nullopt;
    }
    if (map_.getNeutralObjectAt(x, y)) {
        std::cout << "  [База] отказ: на клетке нейтральный объект\n";
        return std::nullopt;
    }
    // 2. деньги
    if (resources_ < info.cost) {
        std::cout << "  [База] отказ: на «" << info.name << "» нужно " << info.cost
                  << " ресурсов, есть " << resources_ << "\n";
        return std::nullopt;
    }

    int id = nextBuildingId_++;
    buildings_.emplace_back(id, type, x, y);
    resources_ -= info.cost;
    std::cout << "  [База] построено: " << info.name << " #" << id << " (-" << info.cost
              << ", осталось " << resources_ << ")\n";

    return id;
}

bool Base::distribute(int buildingId, int amount) {
    if (amount <= 0) {
        std::cout << "  [База] отказ: количество должно быть больше 0\n";
        return false;
    }
    Building* building = editableBuilding(buildingId);
    if (!building) {
        std::cout << "  [База] отказ: нет здания #" << buildingId << "\n";
        return false;
    }
    if (resources_ < amount) {
        std::cout << "  [База] отказ: свободных ресурсов " << resources_ << ", а нужно " << amount << "\n";
        return false;
    }

    // ресурсы переходят из одного места учёта в другое: сумма не меняется
    resources_ -= amount;
    building->deposit(amount);
    std::cout << "  [База] " << building->info().name << " #" << buildingId << ": склад +" << amount
              << " (на складе " << building->stock() << ", свободно " << resources_ << ")\n";
    return true;
}

bool Base::research(Technology technology) {
    const TechnologyInfo& info = technologyInfo(technology);

    if (isResearched(technology)) {
        std::cout << "  [База] отказ: «" << info.name << "» уже изучено\n";
        return false;
    }

    Building* forge = nullptr;
    bool hasForge = false;
    for (Building& building : buildings_) {
        if (!building.canResearch()) {
            continue;
        }
        hasForge = true;
        if (building.stock() >= info.cost) {
            forge = &building;
            break;
        }
    }
    if (!hasForge) {
        std::cout << "  [База] отказ: для исследований нужна кузница\n";
        return false;
    }
    if (!forge) {
        std::cout << "  [База] отказ: на складе кузницы нет " << info.cost
                  << " ресурсов — выделите их командой distribute\n";
        return false;
    }

    forge->withdraw(info.cost);
    researched_.insert(technology);
    applyUpgrades(); // бонус получают и уже живые юниты
    std::cout << "  [База] изучено: " << info.name << " (атака +" << info.attackBonus
              << ", броня +" << info.armorBonus << ")\n";
    return true;
}

bool Base::produceUnit(int buildingId, const UnitFactory& factory, UnitKind kind, int x, int y) {
    Building* building = editableBuilding(buildingId);
    if (!building) {
        std::cout << "  [База] отказ: нет здания #" << buildingId << "\n";
        return false;
    }
    if (building->stock() < kUnitCost) {
        std::cout << "  [База] отказ: на складе «" << building->info().name << "» #" << buildingId
                  << " " << building->stock() << " из " << kUnitCost << " — выделите ресурсы командой distribute\n";
        return false;
    }
    if (!placeUnit(factory, kind, x, y)) {
        return false;
    }

    building->withdraw(kUnitCost);
    return true;
}

void Base::applyUpgrades() {
    for (int id : unitIds_) {
        Unit* unit = field_.findById(id);
        if (unit) {
            unit->setUpgradeBonus(upgradeAttack(), upgradeArmor());
        }
    }
}

bool Base::occupies(int x, int y) const {
    if (x == x_ && y == y_) {
        return true;
    }

    for (const Building& building : buildings_) {
        if (building.x() == x && building.y() == y) {
            return true;
        }
    }

    return false;
}

Building* Base::editableBuilding(int buildingId) {
    for (Building& building : buildings_) {
        if (building.id() == buildingId) {
            return &building;
        }
    }

    return nullptr;
}

const Building* Base::findBuilding(int buildingId) const {
    for (const Building& building : buildings_) {
        if (building.id() == buildingId) {
            return &building;
        }
    }
    return nullptr;
}

const std::vector<Building>& Base::buildings() const {
    return buildings_;
}

bool Base::isResearched(Technology technology) const {
    return researched_.count(technology) == 1;
}

int Base::upgradeAttack() const {
    int sum = 0;
    for (Technology technology : researched_) {
        sum += technologyInfo(technology).attackBonus;
    }

    return sum;
}

int Base::upgradeArmor() const {
    int sum = 0;
    for (Technology technology : researched_) {
        sum += technologyInfo(technology).armorBonus;
    }

    return sum;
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

int Base::totalResources() const {
    int total = resources_;
    for (const Building& building : buildings_) {
        total += building.stock();
    }

    return total;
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
