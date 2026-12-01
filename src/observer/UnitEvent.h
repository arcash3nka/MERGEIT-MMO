#pragma once
#include <string>

// тип события юнита
enum class UnitEventType {
    Created,
    Damaged,
    Destroyed
};

// событие, которое юнит отправляет подписчикам
// данные лежат в самом событии (push-модель)
// подписчику не нужно обращаться к юниту
class UnitEvent {
private:
    UnitEventType type_;
    int unitId_;
    int damage_;
    long timestamp_; // порядковый номер события

    // номер следующего события
    // static: один счётчик на весь класс, а не у каждого события свой
    static long nextTimestamp_;

public:
    UnitEvent(UnitEventType type, int unitId, int damage = 0);

    UnitEventType type() const;
    int unitId() const;
    int damage() const; // для Damaged — сколько hp потерял юнит
    long timestamp() const; // порядковый номер события

    std::string typeName() const; // "Created" / "Damaged" / "Destroyed" — для логов
};
