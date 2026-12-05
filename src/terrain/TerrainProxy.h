#pragma once
#include "terrain/Terrain.h"
#include "logging/ILogger.h"

// заместитель клетки
// тот же контракт, что у Terrain, поэтому клиент не отличает прокси от настоящей клетки
// правил сам не считает: проверяет запрос, пишет лог и передаёт расчёт настоящей клетке
class TerrainProxy : public Terrain {
private:
    // настоящая клетка; ссылка, а не владение: клеткой владеет TerrainMap
    const Terrain& real_;
    ILogger& logger_;

public:
    explicit TerrainProxy(const Terrain& real, ILogger& logger);

    // мёртвый юнит — проход запрещён без обращения к клетке
    bool isPassable(const Unit& unit) const override;
    // проверяет контракт: множитель > 0, иначе std::logic_error
    double speedMultiplier(const Unit& unit) const override;
    // мёртвому бонус 0; проверяет контракт: бонус >= 0
    int defenseBonus(const Unit& unit) const override;

    std::string name() const override;
    char symbol() const override;
};
