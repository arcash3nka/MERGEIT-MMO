#pragma once
#include <set>
#include "attributes/Health.h"
#include "factories/UnitFactory.h"
#include "observer/IObserver.h"

// объявления без #include: база хранит только ссылки, устройство нужно лишь в .cpp
class GameField;
class TerrainMap;

// база игрока: создаёт юнитов через фабрики, ведёт их учёт, хранит ресурсы
// IObserver: подписана на своих юнитов и узнаёт об их гибели (паттерн «Наблюдатель»)
class Base : public IObserver {
private:
    int x_;
    int y_;
    Health health_; // атрибут из ЛР1 (композиция)
    int defenseLevel_;
    int resources_;
    int maxUnits_;

    // учёт своих юнитов — только ID: не указатели (они повиснут, когда поле удалит юнита)
    // и не копии (это был бы второй мир, а не наблюдение)
    std::set<int> unitIds_;

    // поле и карта принадлежат GameController; база с ними работает, но не владеет
    GameField& field_;
    const TerrainMap& map_;

public:
    Base(GameField& field, const TerrainMap& map, int x, int y, int maxUnits);

    // копия базы держала бы те же ссылки и дублировала бы подписки — запрещаем
    Base(const Base&) = delete;
    Base& operator=(const Base&) = delete;

    // отписывается от всех своих живых юнитов: у них не останется висящего указателя на базу
    ~Base() override;

    // все проверки — до изменения состояния
    // false — отказ: ни база, ни поле не изменились, частично созданного юнита нет
    bool createUnit(const UnitFactory& factory, UnitKind kind, int x, int y);

    // убрать юнита с поля; если он ещё учтён — снять с учёта (лимит освобождается один раз)
    // false — такого юнита на поле нет
    bool removeUnit(int unitId);

    // в колбэке только меняем учёт; юнита здесь НЕ удаляем: его takeDamage ещё выполняется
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
