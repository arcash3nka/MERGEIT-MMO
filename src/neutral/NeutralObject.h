#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include "neutral/NeutralObjectType.h"
#include "neutral/strategies/IInteractionStrategy.h"
#include "save/RestoreKey.h"

class Unit;
class Base;

// нейтральный объект на карте: сундук, ловушка, алтарь, источник
// что именно он делает с юнитом — решает стратегия в поле strategy_
// (паттерн «Стратегия»: роль Context)
class NeutralObject {
private:
    // счетчики ID для нейтральных объектов
    // необходимы для реализации команды collect
    static int nextId_;
    int id_;

protected:
    // объект владеет своей стратегией: удаляется объект — удаляется и стратегия
    std::unique_ptr<IInteractionStrategy> strategy_;

    explicit NeutralObject(std::unique_ptr<IInteractionStrategy> strategy);

    // замена стратегии: старая удаляется автоматически (unique_ptr)
    void setStrategy(std::unique_ptr<IInteractionStrategy> strategy);

public:
    virtual ~NeutralObject() = default;

    // юнит закончил ход на клетке объекта
    virtual bool interact(Unit& unit, Base& base) = 0;

    virtual std::string name() const = 0;
    virtual char symbol() const = 0;
    virtual bool isActive() const = 0; // можно ли ещё взаимодействовать
    virtual bool givesResources() const; // можно ли собрать с объекты ресурсы

    // вид объекта
    // чтобы при загрузке создать нужный класс
    virtual NeutralObjectType objectType() const = 0;
    // сила эффекта
    // хранит сам объект
    virtual int power() const = 0;

    // прежний ID из сохранения
    // работает только при загрузке мира через RestoreKey
    void restoreId(const RestoreKey& key, int id);
    // счетчик ID как у Unit
    static int nextId();
    static void reserveIds(int next);

    int id() const;

    // что делает текущая стратегия — для вывода
    std::string effect() const;
};

std::ostream& operator<<(std::ostream& out, const NeutralObject& object);
