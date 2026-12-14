#include "spatialGrid.h"
#include "Vegetation.h"
#include "Prey.h"
#include "Predator.h"

#include <algorithm>
#include <cmath>

template<typename T>
SpatialGrid<T>::SpatialGrid(float w, float h, float cellSize)
    : width(w), height(h), cellSize(cellSize) {
    gridWidth = static_cast<int>(width / cellSize);
    gridHeight = static_cast<int>(height / cellSize);
    cells.resize(gridWidth * gridHeight);
}

template<typename T>
int SpatialGrid<T>::cellX(float x) const {
    int c = static_cast<int>(x / cellSize);
    if (c < 0) c = 0;
    if (c >= gridWidth) c = gridWidth - 1;
    return c;
}

template<typename T>
int SpatialGrid<T>::cellY(float y) const {
    int r = static_cast<int>(y / cellSize);
    if (r < 0) r = 0;
    if (r >= gridHeight) r = gridHeight - 1;
    return r;
}

template<typename T>
int SpatialGrid<T>::cellIndex(sf::Vector2f pos) const {
    return cellY(pos.y) * gridWidth + cellX(pos.x);
}

template<typename T>
void SpatialGrid<T>::rebuildGrid(const std::vector<std::unique_ptr<T>>& objects) {
    clear();

    for (const auto& obj : objects) {
        if (obj->isAlive()) {
            cells[cellIndex(obj->getPosition())].push_back(obj.get());
        }
    }
}

template<typename T>
void SpatialGrid<T>::clear() {
    for (auto& cell : cells) {
        cell.clear();
    }
}

template class SpatialGrid<Vegetation>;
template class SpatialGrid<Prey>;
template class SpatialGrid<Predator>;
