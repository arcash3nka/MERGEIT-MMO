#include "terrain/TerrainMap.h"
#include <stdexcept>
#include <utility> // std::move
#include "terrain/Forest.h"
#include "terrain/Plain.h"
#include "terrain/Swamp.h"

TerrainMap::TerrainMap(const std::vector<std::string>& layout, ILogger& logger)
    : width_(0),
      height_(static_cast<int>(layout.size())),
      terrains_(),
      proxies_(),
      objects_() {
    if (layout.empty() || layout[0].empty()) {
        throw std::invalid_argument("TerrainMap::TerrainMap: empty layout");
    }
    width_ = static_cast<int>(layout[0].size());

    for (const std::string& row : layout) {
        if (static_cast<int>(row.size()) != width_) {
            throw std::invalid_argument("TerrainMap::TerrainMap: rows must have equal length");
        }
        for (char symbol : row) {
            switch (symbol) {
                case '.': {
                    terrains_.push_back(std::make_unique<Plain>());
                    break;
                }
                case '^': {
                    terrains_.push_back(std::make_unique<Forest>());
                    break;
                }
                case '~': {
                    terrains_.push_back(std::make_unique<Swamp>());
                    break;
                }
                default: {
                    throw std::invalid_argument("TerrainMap::TerrainMap: unknown terrain symbol");
                }
            }
        }
    }

    // прокси создаём, когда все клетки уже на месте
    // reserve: вектор не будет перевыделять память и копировать прокси по ходу заполнения
    proxies_.reserve(terrains_.size());
    for (const std::unique_ptr<Terrain>& terrain : terrains_) {
        proxies_.emplace_back(*terrain, logger);
    }

    // объектов пока нет: все клетки nullptr
    objects_.resize(terrains_.size());
}

int TerrainMap::index(int x, int y) const {
    return y * width_ + x;
}

void TerrainMap::checkBounds(int x, int y) const {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        throw std::out_of_range("TerrainMap::checkBounds: coordinates out of map");
    }
}

int TerrainMap::width() const {
    return width_;
}

int TerrainMap::height() const {
    return height_;
}

const Terrain& TerrainMap::terrainAt(int x, int y) const {
    checkBounds(x, y);
    // наружу — прокси, а не настоящая клетка: проверки и лог обойти нельзя
    return proxies_[index(x, y)];
}

bool TerrainMap::placeObject(int x, int y, std::unique_ptr<NeutralObject> object) {
    if (!object) {
        throw std::invalid_argument("TerrainMap::placeObject: object is null");
    }
    checkBounds(x, y);

    std::unique_ptr<NeutralObject>& cell = objects_[index(x, y)];
    if (cell) {
        return false;
    }

    cell = std::move(object);
    return true;
}

NeutralObject* TerrainMap::getNeutralObjectAt(int x, int y) {
    checkBounds(x, y);
    return objects_[index(x, y)].get();
}

const NeutralObject* TerrainMap::getNeutralObjectAt(int x, int y) const {
    checkBounds(x, y);
    return objects_[index(x, y)].get();
}
