#pragma once
#include <set>
#include "attributes/Health.h"
#include "factories/UnitFactory.h"
#include "observer/IObserver.h"

class GameField;
class TerrainMap;

// база игрока
// создаёт юнитов через фабрики, ведёт их учёт, хранит ресурсы
// IObserver: подписан на своих юнитов и узнаёт об их гибели
class Base : public IObserver {
private:
    int x_;
    int y_;
    Health health_;
    int defenseLevel_;
    int resources_;
    int maxUnits_;

    // учёт своих юнитов — только ID: не указатели
    // иначе указатели повиснут, когда поле удалит юнита
    // и не копии - это был бы второй мир, а не наблюдение
    std::set<int> unitIds_; // хранение уникальных id в отсортированном массиве

    // поле и карта принадлежат GameController; база с ними работает, но не владеет
    GameField& field_;
    const TerrainMap& map_;

public:
    Base(GameField& field, const TerrainMap& map, int x, int y, int maxUnits);

    // копия базы держала бы те же ссылки и дублировала бы подписки — нельзя
    Base(const Base&) = delete;
    Base& operator=(const Base&) = delete;

    // отписывается от всех своих живых юнитов
    // у них не останется висящего указателя на базу
    ~Base() override;

    // все проверки — до изменения состояния
    // false — отказ: ни база, ни поле не изменились, частично созданного юнита нет
    bool createUnit(const UnitFactory& factory, UnitKind kind, int x, int y);

    // убрать юнита с поля + снять с учета
    bool removeUnit(int unitId);

    // для Observer - колбэк для связи
    // в колбэке только меняем учёт
    // юнита здесь НЕ удаляем - его takeDamage ещё выполняется
    void onUnitEvent(const UnitEvent& event) override;

    void addResources(int amount);

    int x() const;
    int y() const;
    int unitCount() const;
    int maxUnits() const;
    int resources() const;
    int health() const;
    int maxHealth() const;
    int defenseLevel() const;
    bool hasUnit(int unitId) const;

    static int unitCost(); // цена одного юнита в ресурсах
};
