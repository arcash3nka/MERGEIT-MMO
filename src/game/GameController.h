#pragma once
#include <memory>
#include <string>
#include <vector>
#include "base/Base.h"
#include "field/GameField.h"
#include "terrain/TerrainMap.h"

// игровой мир ЛР2: собирает поле, карту и базу, проверяет правила хода и атаки
// через него работают сценарии 6–9 и главный экран
// как мир выглядит на экране, решает не он, а ui/Console
class GameController {
private:
    // порядок объявления важен: поля создаются сверху вниз, а удаляются снизу вверх
    // base_ удалится первой — пока поле ещё живо, и успеет отписаться от юнитов
    GameField field_;
    TerrainMap map_;
    Base base_;

    // убрать с поля погибших — ПОСЛЕ действия, а не внутри уведомления
    void removeDeadUnits();

public:
    // layout — раскладка ландшафта; размер поля берётся из неё
    GameController(const std::vector<std::string>& layout, int baseX, int baseY, int baseMaxUnits);

    // base_ держит ссылки на field_ и map_: копия указывала бы на чужие объекты
    GameController(const GameController&) = delete;
    GameController& operator=(const GameController&) = delete;

    bool spawnUnit(const UnitFactory& factory, UnitKind kind, int x, int y);
    // false — клетка базы, занята юнитом или объектом
    bool placeObject(int x, int y, std::unique_ptr<NeutralObject> object);

    // ход: скорость, проходимость, занятость — всё проверяется ДО изменения поля
    // при отказе координаты юнита не меняются
    bool moveUnit(int fromX, int fromY, int toX, int toY);

    // атака юнита юнитом с учётом бонуса защиты клетки цели
    bool attack(int attackerX, int attackerY, int targetX, int targetY);

    const GameField& field() const;
    const TerrainMap& map() const;
    const Base& base() const;
    Unit* unitAt(int x, int y); // nullptr — клетка пуста
};
