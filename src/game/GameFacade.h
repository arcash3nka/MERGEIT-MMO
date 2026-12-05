#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "game/ActionResult.h"
#include "game/Cell.h"
#include "game/GameMediator.h"
#include "game/StatsSection.h"
#include "game/UnitType.h"
#include "handlers/Handler.h"
#include "logging/LoggingProxy.h"

class NeutralObject;

// паттерн "Фасад"
// единая точка входа для всего, что делает игрок
class GameFacade {
private:
    LoggingProxy logger_;
    GameMediator mediator_;
    std::unique_ptr<Handler> chain_; // первое звено, оно же владеет остальными

    static std::unique_ptr<Handler> buildChain();

    void logUser(LogLevel level, const std::string& message);

public:
    GameFacade(const std::vector<std::string>& layout, int baseX, int baseY, int baseMaxUnits);

    // посредник не копируется и не перемещается (база держит ссылки на его поля) — фасад тоже
    GameFacade(const GameFacade&) = delete;
    GameFacade& operator=(const GameFacade&) = delete;

    // ввод игрока: разбор цепочкой и выполнение получившейся команды
    // неизвестная команда и неверные аргументы -> отказ без изменений мира
    ActionResult processInput(const std::string& input);

    // управление журналом командами set_logger / set_format
    ActionResult setLogger(const std::string& type, const std::string& fileName);
    ActionResult setFormat(const std::string& type);

    // вспомогательные операции
    ActionResult createUnit(UnitType type, Cell cell);
    ActionResult moveUnit(int unitId, Cell to);
    ActionResult attack(int attackerId, int targetId);
    ActionResult collectResource(int unitId, int objectId);
    ActionResult heal(int healerId, int targetId);
    ActionResult buildBuilding(BuildingType type, Cell cell);
    ActionResult research(Technology technology);
    ActionResult distributeResources(int buildingId, int amount);
    ActionResult produceUnit(UnitType type, int buildingId, std::optional<Cell> at);

    // запросы
    ActionResult getStats(StatsSection section) const;
    ActionResult getUnitStats(int unitId) const;
    ActionResult help() const;

    // подготовка мира до начала игры
    bool placeObject(int x, int y, std::unique_ptr<NeutralObject> object);

    // мир только для чтения
    const GameMediator& world() const;
};
