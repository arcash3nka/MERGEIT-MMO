#pragma once
#include <iosfwd>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <optional>
#include "attributes/Health.h"
#include "base/Building.h"
#include "base/Technology.h"
#include "factories/UnitFactory.h"
#include "logging/ILogger.h"
#include "logging/UnitLogObserver.h"
#include "observer/IObserver.h"
#include "save/GameData.h"
#include "save/RestoreKey.h"

class GameField;
class TerrainMap;

// база игрока
// создаёт юнитов через фабрики, ведёт их учёт, хранит ресурсы
// владеет зданиями и знает изученные технологии
// IObserver: подписан на своих юнитов и узнаёт об их гибели
class Base : public IObserver {
private:
    int x_;
    int y_;
    Health health_;
    int defenseLevel_;
    // свободные ресурсы базы
    // вместе со складом зданий будет единый учет ресурсов
    int resources_;
    int maxUnits_;

    // учёт своих юнитов — только ID: не указатели
    // иначе указатели повиснут, когда поле удалит юнита
    // и не копии - это был бы второй мир, а не наблюдение
    std::set<int> unitIds_; // хранение уникальных id в отсортированном массиве

    // здания базы
    // база владеет этими зданиями
    // хранятся они по значению
    std::vector<Building> buildings_;
    int nextBuildingId_; // ID каждого здания базы
    std::set<Technology> researched_; // изученные технологии

    // поле и карта принадлежат GameMediator; база с ними работает, но не владеет
    GameField& field_;
    const TerrainMap& map_;

    // журнал принадлежит фасаду
    ILogger& logger_;
    // подписчит журналист: база подписывает его вместе с собой на каждого юнита
    UnitLogObserver unitLog_;

    void log(LogLevel level, const std::string& message) const;

    // общий путь создания юнита для createUnit и produceUnit
    // проверки, фабрики, поле и тд
    // ресурсы не списывает
    const Unit* placeUnit(const UnitFactory& factory, UnitKind kind, int x, int y);

    // выдать бонусы за исследования
    void applyUpgrades();

    // то же самое, что и findBuilding, но с правом менять склад только внутри базы
    Building* editableBuilding(int buildingId);

public:
    Base(GameField& field, const TerrainMap& map, int x, int y, int maxUnits, ILogger& logger);

    // база из снимка: ресурсы, здания со складами, изученные технологии
    // данные противоречат правилам базы -> SaveError
    Base(GameField& field, const TerrainMap& map, const BaseData& data, const std::vector<Technology>& researched, ILogger& logger);

    // копия базы держала бы те же ссылки и дублировала бы подписки — нельзя
    Base(const Base&) = delete;
    Base& operator=(const Base&) = delete;

    // отписывается от всех своих живых юнитов
    // у них не останется висящего указателя на базу
    ~Base() override;

    // все проверки — до изменения состояния
    // false — отказ: ни база, ни поле не изменились, частично созданного юнита нет
    // платит из свободных ресурсов самой базы
    bool createUnit(const UnitFactory& factory, UnitKind kind, int x, int y);

    // убрать юнита с поля + снять с учета
    bool removeUnit(int unitId);

    // для Observer - колбэк для связи
    // в колбэке только меняем учёт
    // юнита здесь НЕ удаляем - его takeDamage ещё выполняется
    void onUnitEvent(const UnitEvent& event) override;

    void addResources(int amount);

    // для зданий
    std::optional<int> build(BuildingType type, int x, int y); // построить здание на свободной клетке
    bool distribute(int buildingId, int amount); // переложить ресурсы из склада базы в склад здания
    bool research(Technology technology); // изучить технологию
    bool produceUnit(int buildingId, const UnitFactory& factory, UnitKind kind, int x, int y); // создать юнита в здании
    bool occupies(int x, int y) const; // проверка: занята ли клетка базой или её зданием

    // геттеры
    const Building* findBuilding(int buildingId) const; // nullptr - нет такого здания
    const std::vector<Building>& buildings() const;
    bool isResearched(Technology technology) const;
    int upgradeAttack() const;
    int upgradeArmor() const;

    int x() const;
    int y() const;
    int unitCount() const;
    int maxUnits() const;
    int resources() const; // свободные ресурсы
    int totalResources() const; // ресурсы свободные + на складах зданий
    int health() const;
    int maxHealth() const;
    int defenseLevel() const;
    bool hasUnit(int unitId) const;
    int nextBuildingId() const; // какой ID получит следующее здание — для снимка

    // прием восстановленного юнита (только загрузка мира — RestoreKey)
    // отказ -> SaveError, при этом база не меняется
    void restoreUnit(const RestoreKey& key, std::unique_ptr<Unit> unit);

    static int unitCost(); // цена одного юнита в ресурсах
};

std::ostream& operator<<(std::ostream& out, const Base& base);
