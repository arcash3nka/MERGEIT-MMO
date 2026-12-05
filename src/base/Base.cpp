#include "base/Base.h"
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility> // std::move
#include "field/GameField.h"
#include "terrain/TerrainMap.h"
#include "util/ToString.h"

namespace {
    constexpr int kHealth = 500;
    constexpr int kDefenseLevel = 20;
    constexpr int kStartResources = 200;
    constexpr int kUnitCost = 50;

    std::string point(int x, int y) {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ")";
    }
}

Base::Base(GameField& field, const TerrainMap& map, int x, int y, int maxUnits, ILogger& logger)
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
      map_(map),
      logger_(logger),
      unitLog_(logger) {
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
            unit->unsubscribe(&unitLog_);
            unit->unsubscribe(this);
        }
    }
}

void Base::log(LogLevel level, const std::string& message) const {
    logger_.log(LogEvent(level, "BASE", message));
}

const Unit* Base::placeUnit(const UnitFactory& factory, UnitKind kind, int x, int y) {
    // 1. проверки самой базы — ещё ничего не создано
    if (unitCount() >= maxUnits_) {
        log(LogLevel::Warning, "отказ: достигнут лимит " + std::to_string(maxUnits_) + " юнитов");
        return nullptr;
    }
    if (occupies(x, y)) {
        log(LogLevel::Warning, "отказ: клетка " + point(x, y) + " занята базой или зданием");
        return nullptr;
    }
    // вне карты — исключение, как и в GameField: это ошибка вызывающего кода
    const Terrain& cell = map_.terrainAt(x, y);
    if (map_.getNeutralObjectAt(x, y)) {
        log(LogLevel::Warning, "отказ: на клетке " + point(x, y) + " нейтральный объект");
        return nullptr;
    }

    // 2. фабрика решает, какой класс создать (виртуальный вызов)
    std::unique_ptr<Unit> unit = factory.createUnit(kind, x, y);

    // 3. проходимость — через прокси клетки
    if (!cell.isPassable(*unit)) {
        log(LogLevel::Warning, "отказ: " + unit->getType() + " не может стоять на клетке «" + cell.name() + "»");
        return nullptr; // unit удалится сам: unique_ptr выходит из области видимости
    }

    // 4. поле; указатель берём ДО std::move — после него unit пуст
    Unit* raw = unit.get();
    if (!field_.addUnit(std::move(unit))) {
        log(LogLevel::Warning, "отказ: клетка " + point(x, y) + " занята или поле заполнено");
        return nullptr; // юнит уничтожен внутри addUnit вместе с параметром
    }

    // 5. только теперь, когда поле владеет юнитом, меняем состояние базы
    // журнал подписываем ПЕРВЫМ: при гибели сначала запись «уничтожен», потом «место освободилось»
    raw->subscribe(&unitLog_);
    raw->subscribe(this);
    unitIds_.insert(raw->id());
    raw->setUpgradeBonus(upgradeAttack(), upgradeArmor()); // новый юнит сразу с изученными технологиями
    raw->notify(UnitEvent(UnitEventType::Created, *raw));
    return raw;
}

bool Base::createUnit(const UnitFactory& factory, UnitKind kind, int x, int y) {
    // деньги проверяем ДО размещения, списываем ПОСЛЕ: при любом отказе ресурсы целы
    if (resources_ < kUnitCost) {
        log(LogLevel::Warning, "отказ: не хватает ресурсов (" + std::to_string(resources_) + " из "
                                   + std::to_string(kUnitCost) + ")");
        return false;
    }
    const Unit* unit = placeUnit(factory, kind, x, y);
    if (!unit) {
        return false;
    }
    resources_ -= kUnitCost;
    log(LogLevel::Info, "создан " + toString(*unit) + " в " + point(x, y) + " за " + std::to_string(kUnitCost)
                            + " | " + toString(*this));
    return true;
}

bool Base::removeUnit(int unitId) {
    Unit* unit = field_.findById(unitId);
    if (!unit) {
        unitIds_.erase(unitId);
        return false;
    }

    unit->unsubscribe(&unitLog_);
    unit->unsubscribe(this);
    // если юнит погиб, его уже сняли с учёта в onUnitEvent — erase вернёт 0, лимит второй раз не освобождаем
    if (unitIds_.erase(unitId) == 1) {
        log(LogLevel::Info, toString(*unit) + " снят с учёта (" + std::to_string(unitCount()) + "/"
                                + std::to_string(maxUnits_) + ")");
    }

    // после removeUnit указатель unit висячий — больше его не трогаем
    int x = unit->x();
    int y = unit->y();
    field_.removeUnit(x, y);
    return true;
}

void Base::onUnitEvent(const UnitEvent& event) {
    // база следит только за учётом; ход, атаку и урон в журнал пишет UnitLogObserver
    if (event.type() != UnitEventType::Destroyed) {
        return;
    }
    // erase вернёт 1 только в первый раз: лимит освобождается ровно один раз
    if (unitIds_.erase(event.unitId()) == 1) {
        log(LogLevel::Info, "место освободилось после гибели " + event.unit() + " (" + std::to_string(unitCount())
                                + "/" + std::to_string(maxUnits_) + ")");
        // отписка прямо в колбэке безопасна: notify обходит копию списка
        // (поэтому UnitLogObserver эту же запись Destroyed всё равно получит)
        Unit* unit = field_.findById(event.unitId());
        if (unit) {
            unit->unsubscribe(&unitLog_);
            unit->unsubscribe(this);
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
        log(LogLevel::Warning, "отказ: клетка " + point(x, y) + " занята базой или зданием");
        return std::nullopt;
    }
    if (field_.getUnit(x, y)) {
        log(LogLevel::Warning, "отказ: на клетке " + point(x, y) + " стоит юнит");
        return std::nullopt;
    }
    if (map_.getNeutralObjectAt(x, y)) {
        log(LogLevel::Warning, "отказ: на клетке " + point(x, y) + " нейтральный объект");
        return std::nullopt;
    }
    // 2. деньги
    if (resources_ < info.cost) {
        log(LogLevel::Warning, "отказ: на «" + info.name + "» нужно " + std::to_string(info.cost)
                                   + " ресурсов, есть " + std::to_string(resources_));
        return std::nullopt;
    }

    int id = nextBuildingId_++;
    buildings_.emplace_back(id, type, x, y);
    resources_ -= info.cost;
    log(LogLevel::Info, "построено: " + info.name + " #" + std::to_string(id) + " в " + point(x, y) + " (-"
                            + std::to_string(info.cost) + ") | " + toString(*this));

    return id;
}

bool Base::distribute(int buildingId, int amount) {
    if (amount <= 0) {
        log(LogLevel::Warning, "отказ: количество должно быть больше 0");
        return false;
    }
    Building* building = editableBuilding(buildingId);
    if (!building) {
        log(LogLevel::Warning, "отказ: нет здания #" + std::to_string(buildingId));
        return false;
    }
    if (resources_ < amount) {
        log(LogLevel::Warning, "отказ: свободных ресурсов " + std::to_string(resources_) + ", а нужно "
                                   + std::to_string(amount));
        return false;
    }

    // ресурсы переходят из одного места учёта в другое: сумма не меняется
    resources_ -= amount;
    building->deposit(amount);
    log(LogLevel::Info, building->info().name + " #" + std::to_string(buildingId) + ": склад +"
                            + std::to_string(amount) + " (на складе " + std::to_string(building->stock())
                            + ", свободно " + std::to_string(resources_) + ")");
    return true;
}

bool Base::research(Technology technology) {
    const TechnologyInfo& info = technologyInfo(technology);

    if (isResearched(technology)) {
        log(LogLevel::Warning, "отказ: «" + info.name + "» уже изучено");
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
        log(LogLevel::Warning, "отказ: для исследований нужна кузница");
        return false;
    }
    if (!forge) {
        log(LogLevel::Warning, "отказ: на складе кузницы нет " + std::to_string(info.cost)
                                   + " ресурсов — выделите их командой distribute");
        return false;
    }

    forge->withdraw(info.cost);
    researched_.insert(technology);
    applyUpgrades(); // бонус получают и уже живые юниты
    log(LogLevel::Info, "изучено: " + info.name + " (атака +" + std::to_string(info.attackBonus) + ", броня +"
                            + std::to_string(info.armorBonus) + ")");
    return true;
}

bool Base::produceUnit(int buildingId, const UnitFactory& factory, UnitKind kind, int x, int y) {
    Building* building = editableBuilding(buildingId);
    if (!building) {
        log(LogLevel::Warning, "отказ: нет здания #" + std::to_string(buildingId));
        return false;
    }
    if (building->stock() < kUnitCost) {
        log(LogLevel::Warning, "отказ: на складе «" + building->info().name + "» #" + std::to_string(buildingId)
                                   + " " + std::to_string(building->stock()) + " из " + std::to_string(kUnitCost)
                                   + " — выделите ресурсы командой distribute");
        return false;
    }
    const Unit* unit = placeUnit(factory, kind, x, y);
    if (!unit) {
        return false;
    }

    building->withdraw(kUnitCost);
    log(LogLevel::Info, building->info().name + " #" + std::to_string(buildingId) + " произвело " + toString(*unit)
                            + " в " + point(x, y) + " | " + toString(*this));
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

// ===================== вывод =====================
// единое строковое представление базы: где стоит, сколько здоровья, юнитов и свободных ресурсов
std::ostream& operator<<(std::ostream& out, const Base& base) {
    out << "Base (" << base.x() << ", " << base.y() << ") hp " << base.health() << "/" << base.maxHealth()
        << ", юнитов " << base.unitCount() << "/" << base.maxUnits() << ", ресурсов " << base.resources();
    return out;
}
