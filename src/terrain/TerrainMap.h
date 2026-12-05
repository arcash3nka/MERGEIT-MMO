#pragma once
#include <memory>
#include <string>
#include <vector>
#include "logging/ILogger.h"
#include "neutral/NeutralObject.h"
#include "terrain/Terrain.h"
#include "terrain/TerrainProxy.h"

// карта ландшафта и нейтральных объектов
// матрица хранится одним вектором, как в GameField: клетка (x, y) — индекс y * width + x
// копировать нельзя (unique_ptr), перемещать можно: объекты в куче не двигаются,
// поэтому ссылки real_ внутри прокси остаются верными
class TerrainMap {
private:
    int width_;
    int height_;

    std::vector<std::unique_ptr<Terrain>> terrains_; // настоящие клетки: карта ими владеет
    std::vector<TerrainProxy> proxies_; // по прокси на клетку; наружу отдаются только они
    std::vector<std::unique_ptr<NeutralObject>> objects_; // nullptr — объекта нет

    int index(int x, int y) const;
    void checkBounds(int x, int y) const; // вне карты — std::out_of_range

public:
    // раскладка — строки одинаковой длины: '.' равнина, '^' лес, '~' болото
    // ландшафт задаётся один раз и дальше не меняется
    TerrainMap(const std::vector<std::string>& layout, ILogger& logger);

    int width() const;
    int height() const;

    // клетка для расчётов; на самом деле это TerrainProxy, но клиент видит только Terrain
    const Terrain& terrainAt(int x, int y) const;

    // false — на клетке уже есть объект
    bool placeObject(int x, int y, std::unique_ptr<NeutralObject> object);
    NeutralObject* getNeutralObjectAt(int x, int y); // nullptr — объекта нет
    const NeutralObject* getNeutralObjectAt(int x, int y) const;
};
