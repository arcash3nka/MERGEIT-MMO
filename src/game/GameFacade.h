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
    // порядок важен: мир держит ссылку на журнал — журнал объявлен раньше и живёт дольше
    LoggingProxy logger_;
    // ЛР5: мир за указателем — загрузка собирает НОВЫЙ мир в стороне и подменяет указатель целиком
    // GameMediator не копируется и не перемещается (база держит ссылки на его поля), а указатель — да
    std::unique_ptr<GameMediator> mediator_;
    std::unique_ptr<Handler> chain_; // первое звено, оно же владеет остальными

    static std::unique_ptr<Handler> buildChain();

    void logUser(LogLevel level, const std::string& message);

    // ЛР5: успешное игровое действие засчитывается как ход; отказ — нет
    ActionResult countTurn(ActionResult result);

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

    // ===== ЛР5: паттерн «Снимок», роль Originator (GameEngine в ТЗ) =====
    // снимок всего мира; мир не меняется
    GameMemento createMemento() const;
    // полная замена мира снимком; строгая гарантия: новый мир собирается в стороне,
    // противоречие в снимке -> SaveError, а текущий мир остаётся как был
    void restore(const GameMemento& memento);

    // команды save / load: файл + журнал SAVE / LOAD; ошибка -> ActionResult::failure, мир не изменён
    ActionResult saveGame(const std::string& fileName);
    ActionResult loadGame(const std::string& fileName);

    // запросы
    ActionResult getStats(StatsSection section) const;
    ActionResult getUnitStats(int unitId) const;
    ActionResult help() const;

    // подготовка мира до начала игры
    bool placeObject(int x, int y, std::unique_ptr<NeutralObject> object);

    // мир только для чтения
    // ЛР5: после успешного load это уже ДРУГОЙ объект — ссылку не хранить между командами,
    // а брать заново: game.world()
    const GameMediator& world() const;
};
