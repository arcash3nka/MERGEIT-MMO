#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility> // std::move
#include <vector>
#include "game/GameMediator.h"
#include "neutral/Altar.h"
#include "neutral/EnergySource.h"
#include "neutral/Trap.h"
#include "neutral/TreasureChest.h"
#include "save/SaveError.h"
#include "save/SaveFormat.h"

// часть класса GameMediator
namespace {
    std::string point(int x, int y) {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ")";
    }

    // вид юнита по категории и «тяжёлый/лёгкий» — через таблицу ЛР3, без dynamic_cast
    UnitType unitTypeOf(const Unit& unit) {
        UnitKind kind = unit.isHeavy() ? UnitKind::Heavy : UnitKind::Light;
        for (const UnitTypeInfo& info : allUnitTypes()) {
            if (info.category == unit.category() && info.kind == kind) {
                return info.type;
            }
        }
        throw std::logic_error("unitTypeOf: unknown unit");
    }

    // коды ландшафта -> раскладка из символов, которую понимает конструктор TerrainMap
    std::vector<std::string> layoutFrom(const MapData& map) {
        std::vector<std::string> layout;
        layout.reserve(map.terrainTypes.size());
        for (const std::vector<int>& row : map.terrainTypes) {
            std::string line;
            line.reserve(row.size());
            for (int code : row) {
                std::optional<char> symbol = SaveFormat::terrainSymbol(code);
                if (!symbol) {
                    throw SaveError("неизвестный код ландшафта " + std::to_string(code));
                }
                line += *symbol;
            }
            layout.push_back(std::move(line));
        }
        return layout;
    }

    // объект нужного класса и в нужном состоянии; правила многоразовых объектов — здесь
    std::unique_ptr<NeutralObject> makeObject(const NeutralObjectData& data) {
        switch (data.type) {
            case NeutralObjectType::TreasureChest: {
                return std::make_unique<TreasureChest>(data.power, data.isUsed);
            }
            case NeutralObjectType::Trap: {
                return std::make_unique<Trap>(data.power, data.isUsed);
            }
            case NeutralObjectType::Altar: {
                if (data.isUsed || data.power != 0) {
                    throw SaveError("алтарь многоразовый и без силы: isUsed = false, power = 0");
                }
                return std::make_unique<Altar>();
            }
            case NeutralObjectType::EnergySource: {
                if (data.isUsed) {
                    throw SaveError("источник многоразовый: isUsed = false");
                }
                return std::make_unique<EnergySource>(data.power);
            }
        }
        throw std::logic_error("makeObject: unknown NeutralObjectType");
    }
}

// ===================== мир из снимка =====================

GameMediator::GameMediator(const GameMemento& memento, ILogger& logger)
    : logger_(logger),
      field_(memento.mapData().width, memento.mapData().height, memento.mapData().width * memento.mapData().height),
      map_(layoutFrom(memento.mapData()), logger),
      base_(field_, map_, memento.baseData(), memento.gameProgressData().researched, logger),
      infantryFactory_(),
      archerFactory_(),
      cavalryFactory_(),
      turn_(memento.gameProgressData().turnNumber) {
    // ключ создаётся здесь — посредник единственный, кому это разрешено (friend RestoreKey)
    const RestoreKey key;
    for (const NeutralObjectData& data : memento.neutralObjectsData()) {
        restoreObject(key, data);
    }
    for (const UnitData& data : memento.unitsData()) {
        restoreUnit(key, data);
    }
    // новые юниты и объекты получат ID не меньше сохранённых счётчиков
    Unit::reserveIds(memento.gameProgressData().nextUnitId);
    NeutralObject::reserveIds(memento.gameProgressData().nextObjectId);
}

void GameMediator::restoreObject(const RestoreKey& key, const NeutralObjectData& data) {
    const std::string name = "объект #" + std::to_string(data.id);
    if (!inBounds(Cell{data.x, data.y})) {
        throw SaveError(name + ": клетка " + point(data.x, data.y) + " вне карты");
    }

    std::unique_ptr<NeutralObject> object;
    try {
        object = makeObject(data);
    } catch (const SaveError& error) {
        throw SaveError(name + ": " + error.what()); // добавляем, о каком объекте речь
    }
    object->restoreId(key, data.id);

    // placeObject из ЛР2: клетка базы, здания и другой объект — отказ
    if (!placeObject(data.x, data.y, std::move(object))) {
        throw SaveError(name + ": клетка " + point(data.x, data.y) + " занята базой, зданием или другим объектом");
    }
}

void GameMediator::restoreUnit(const RestoreKey& key, const UnitData& data) {
    const std::string name = "юнит #" + std::to_string(data.id);
    if (!inBounds(Cell{data.x, data.y})) {
        throw SaveError(name + ": клетка " + point(data.x, data.y) + " вне карты");
    }

    // те же фабрики, что в игре: класс, max hp, базовые атака и броня — от вида
    const UnitTypeInfo& info = unitTypeInfo(data.type);
    std::unique_ptr<Unit> unit = factoryFor(info.category).createUnit(info.kind, data.x, data.y);
    if (data.health > unit->maxHealth()) {
        throw SaveError(name + ": hp " + std::to_string(data.health) + " больше максимума вида " + info.id + " ("
                        + std::to_string(unit->maxHealth()) + ")");
    }

    // до поля и подписок: событий нет, журнал молчит
    unit->restore(key, data.id, data.health);
    unit->setAttackBonus(data.attackBonus);
    unit->setArmorBonus(data.armorBonus);

    // база ставит на поле, подписывает журнал и себя, выдаёт бонус исследований
    base_.restoreUnit(key, std::move(unit));
}

// ===================== снимок мира =====================

GameMemento GameMediator::createMemento() const {
    // юниты — обходом const-поля через ConstIterator из ЛР1
    std::vector<UnitData> units;
    for (const Unit& unit : field_) {
        if (!unit.isAlive()) {
            continue; // мёртвых посредник убирает после каждого действия; на всякий случай не сохраняем
        }
        UnitData data;
        data.id = unit.id();
        data.type = unitTypeOf(unit);
        data.x = unit.x();
        data.y = unit.y();
        data.health = unit.health();
        data.attackBonus = unit.attackBonus();
        data.armorBonus = unit.armorBonus();
        units.push_back(data);
    }

    BaseData base;
    base.x = base_.x();
    base.y = base_.y();
    base.health = base_.health();
    base.defenseLevel = base_.defenseLevel();
    base.maxUnits = base_.maxUnits();
    base.currentUnits = base_.unitCount();
    base.resources = base_.resources();
    base.nextBuildingId = base_.nextBuildingId();
    for (const Building& building : base_.buildings()) {
        BuildingData data;
        data.id = building.id();
        data.type = building.type();
        data.x = building.x();
        data.y = building.y();
        data.stock = building.stock();
        base.buildings.push_back(data);
    }

    // карта и объекты — одним обходом клеток
    MapData map;
    map.width = map_.width();
    map.height = map_.height();
    std::vector<NeutralObjectData> objects;
    for (int y = 0; y < map_.height(); ++y) {
        std::vector<int> row;
        row.reserve(static_cast<std::size_t>(map_.width()));
        for (int x = 0; x < map_.width(); ++x) {
            // symbol() прокси не журналирует — снимок не оставляет следов в журнале
            std::optional<int> code = SaveFormat::terrainCode(map_.terrainAt(x, y).symbol());
            if (!code) {
                throw std::logic_error("GameMediator::createMemento: terrain without save code");
            }
            row.push_back(*code);

            const NeutralObject* object = map_.getNeutralObjectAt(x, y);
            if (object) {
                NeutralObjectData data;
                data.id = object->id();
                data.type = object->objectType();
                data.x = x;
                data.y = y;
                data.isUsed = !object->isActive();
                data.power = object->power();
                objects.push_back(data);
            }
        }
        map.terrainTypes.push_back(std::move(row));
    }

    GameProgressData progress;
    progress.turnNumber = turn_;
    // порядок таблицы технологий — детерминированный порядок в файле
    for (const TechnologyInfo& info : allTechnologies()) {
        if (base_.isResearched(info.technology)) {
            progress.researched.push_back(info.technology);
        }
    }
    progress.nextUnitId = Unit::nextId();
    progress.nextObjectId = NeutralObject::nextId();

    return GameMemento(std::move(units), std::move(base), std::move(map), std::move(objects), std::move(progress));
}

int GameMediator::turn() const {
    return turn_;
}

void GameMediator::endTurn() {
    ++turn_;
}
