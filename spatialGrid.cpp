#include "spatialGrid.h"
#include "Vegetation.h"
#include "Prey.h"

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
void SpatialGrid<T>::rebuildGrid(const std::vector<T*>& objects) {
    clear();

    for (T* obj : objects) {
        cells[cellIndex(obj->getPosition())].push_back(obj);
    }
}

template<typename T>
template<typename Func>
void SpatialGrid<T>::forEachInRadius(sf::Vector2f pos, float radius, Func&& func) const {
    int minX = cellX(pos.x - radius);
    int maxX = cellX(pos.x + radius);
    int minY = cellY(pos.y - radius);
    int maxY = cellY(pos.y + radius);
    
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {

            int wrapY = y % gridHeight;
            int wrapX = x % gridWidth;
            int idx = wrapY * gridWidth + wrapX;
            // Process objects in this cell
            for (T* obj : cells[idx]) {
                func(obj);
            }
        }
    }
}

template<typename T>
void SpatialGrid<T>::clear() {
    for (auto& cell : cells) {
        cell.clear();
    }
}

template<typename T>
T* SpatialGrid<T>::nearest(sf::Vector2f position, float maxDistance) const {
    T* best = nullptr;
    float bestDist = maxDistance;
    forEachInRadius(position, maxDistance, [&](T* item){
            sf::Vector2f itemPos = item->getPosition();
            float dx = std::fabs(itemPos.x - position.x);
            float dy = std::fabs(itemPos.y - position.y);
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist < bestDist) {
                bestDist = dist;
                best = item;
            }
        });
    return best;
}

template class SpatialGrid<Vegetation>;
template class SpatialGrid<Prey>;