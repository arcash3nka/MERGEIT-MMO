#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "base/Base.h"
#include "factories/ArcherFactory.h"
#include "factories/CavalryFactory.h"
#include "factories/InfantryFactory.h"
#include "field/GameField.h"
#include "game/ActionResult.h"
#include "game/Cell.h"
#include "game/UnitType.h"
#include "logging/ILogger.h"
#include "save/GameMemento.h"
#include "save/RestoreKey.h"
#include "terrain/TerrainMap.h"

// используется паттерн "Посредник"
// ранее GameMediator был GameController
// коллеги — GameField, TerrainMap (+ Proxy), Base (+ здания), NeutralObject (+ Strategy), фабрики
// друг о друге они не знают (база знает поле и карту ещё с ЛР2, но не владеет ими);
// сценарии, где участвуют несколько объектов, собирает здесь посредник
// у коллег нет ссылки на посредника: координация односторонняя, циклов владения нет
// как мир выглядит на экране, решает не он, а ui/Console
class GameMediator {
private:
    // порядок объявления важен: поля создаются сверху вниз, а удаляются снизу вверх
    // base_ удалится первой — пока поле ещё живо, и успеет отписаться от юнитов
    ILogger& logger_;
    GameField field_;
    TerrainMap map_;
    Base base_;

    // фабрики для создания юнитов
    InfantryFactory infantryFactory_;
    ArcherFactory archerFactory_;
    CavalryFactory cavalryFactory_;

    // сколько успешных действий игрока совершено
    int turn_;

    // сборка мира из снимка
    void restoreObject(const RestoreKey& key, const NeutralObjectData& data);
    void restoreUnit(const RestoreKey& key, const UnitData& data);

    void removeDeadUnits();

    const UnitFactory& factoryFor(UnitCategory category) const;
    bool inBounds(Cell cell) const;
    // клетка в пределах карты и на ней нет ничего
    bool isFree(Cell cell) const;
    //где лежит объект с таким ID
    std::optional<Cell> findObjectCell(int objectId) const;

public:
    // layout — раскладка ландшафта; размер поля берётся из неё
    GameMediator(const std::vector<std::string>& layout, int baseX, int baseY, int baseMaxUnits, ILogger& logger);

    // мир из снимка
    // любое противоречие -> SaveError
    GameMediator(const GameMemento& memento, ILogger& logger);

    // base_ держит ссылки на field_ и map_: копия указывала бы на чужие объекты
    GameMediator(const GameMediator&) = delete;
    GameMediator& operator=(const GameMediator&) = delete;

    // действия по координатам
    bool spawnUnit(const UnitFactory& factory, UnitKind kind, int x, int y);
    bool placeObject(int x, int y, std::unique_ptr<NeutralObject> object); // false — клетка базы, занята юнитом или объектом

    // ход: скорость, проходимость, занятость — всё проверяется ДО изменения поля
    // при отказе координаты юнита не меняются
    bool moveUnit(int fromX, int fromY, int toX, int toY);

    // атака юнита юнитом с учётом бонуса защиты клетки цели
    bool attack(int attackerX, int attackerY, int targetX, int targetY);

    // действия игрока по ID
    // в каждом сначала поиск и проверка
    // при отказе состояние мира не меняется
    ActionResult createUnit(UnitType type, Cell cell);
    ActionResult moveUnitById(int unitId, Cell to);
    ActionResult attackById(int attackerId, int targetId);
    ActionResult collectResource(int unitId, int objectId);
    ActionResult heal(int healerId, int targetId);
    ActionResult buildBuilding(BuildingType type, Cell cell);
    ActionResult research(Technology technology);
    ActionResult distributeResources(int buildingId, int amount);
    // юнит появляется рядом со зданием, иначе первая свободная
    ActionResult produceUnit(UnitType type, int buildingId, std::optional<Cell> at);

    const GameField& field() const;
    const TerrainMap& map() const;
    const Base& base() const;
    Unit* unitAt(int x, int y); // nullptr — клетка пуста

    GameMemento createMemento() const; // команда снимка всего мира
    int turn() const;
    void endTurn(); // засчитать ход: вызывает фасад после успешного действия
};
