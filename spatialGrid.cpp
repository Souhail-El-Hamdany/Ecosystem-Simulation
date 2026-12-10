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
template<typename Func>
void SpatialGrid<T>::forEachInRadius(sf::Vector2f pos, float radius, Func&& func) const {
    int minX = cellX(pos.x - radius);
    int maxX = cellX(pos.x + radius);
    int minY = cellY(pos.y - radius);
    int maxY = cellY(pos.y + radius);
    
    if (minX > maxX || minY > maxY) {
        return;
    }
    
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
    float bestDistSquared = maxDistance * maxDistance;

    const int minX = cellX(position.x - maxDistance);
    const int maxX = cellX(position.x + maxDistance);
    const int minY = cellY(position.y - maxDistance);
    const int maxY = cellY(position.y + maxDistance);

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const int idx = y * gridWidth + x;

            // Skip cells whose closest point to `position` is already farther
            // than the best distance found so far - they cannot contain a
            // closer object. This prunes corner cells outside the search
            // circle and tightens as `best` improves.
            const float cellLeft = static_cast<float>(x) * cellSize;
            const float cellTop = static_cast<float>(y) * cellSize;
            const float closestX = std::clamp(position.x, cellLeft, cellLeft + cellSize);
            const float closestY = std::clamp(position.y, cellTop, cellTop + cellSize);
            const float cdx = closestX - position.x;
            const float cdy = closestY - position.y;
            if (cdx * cdx + cdy * cdy > bestDistSquared) {
                continue;
            }

            for (T* item : cells[idx]) {
                sf::Vector2f itemPos = item->getPosition();
                const float dx = itemPos.x - position.x;
                const float dy = itemPos.y - position.y;
                const float distSquared = dx * dx + dy * dy;
                if (distSquared < bestDistSquared) {
                    bestDistSquared = distSquared;
                    best = item;
                }
            }
        }
    }
    return best;
}

template class SpatialGrid<Vegetation>;
template class SpatialGrid<Prey>;
template class SpatialGrid<Predator>;