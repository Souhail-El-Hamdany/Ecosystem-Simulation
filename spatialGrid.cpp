#include "spatialGrid.h"
#include "Vegetation.h"
#include "Prey.h"
#include "Predator.h"

#include <algorithm>
#include <cmath>

namespace {
// Wraps a possibly out-of-range cell coordinate onto the torus.
int wrapCell(int v, int n) {
    int r = v % n;
    return r < 0 ? r + n : r;
}
}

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
    // Cells overlapped by the search square, in unwrapped cell coordinates.
    // Indices wrap on use so the query sees across opposite grid edges,
    // matching the wraparound world boundaries.
    const int minCellX = static_cast<int>(std::floor((pos.x - radius) / cellSize));
    const int maxCellX = static_cast<int>(std::floor((pos.x + radius) / cellSize));
    const int minCellY = static_cast<int>(std::floor((pos.y - radius) / cellSize));
    const int maxCellY = static_cast<int>(std::floor((pos.y + radius) / cellSize));

    const int itX = std::min(maxCellX - minCellX + 1, gridWidth);
    const int itY = std::min(maxCellY - minCellY + 1, gridHeight);

    for (int iy = 0; iy < itY; ++iy) {
        const int y = wrapCell(minCellY + iy, gridHeight);
        for (int ix = 0; ix < itX; ++ix) {
            const int x = wrapCell(minCellX + ix, gridWidth);
            const int idx = y * gridWidth + x;
            // Process objects in this cell
            for (T* obj : cells[idx]) {
                if (obj->isAlive()) {
                    func(obj);
                }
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

    // Cells overlapped by the search square, in unwrapped cell coordinates.
    // Indices wrap on use so the query sees across opposite grid edges,
    // matching the wraparound world boundaries.
    const int minCellX = static_cast<int>(std::floor((position.x - maxDistance) / cellSize));
    const int maxCellX = static_cast<int>(std::floor((position.x + maxDistance) / cellSize));
    const int minCellY = static_cast<int>(std::floor((position.y - maxDistance) / cellSize));
    const int maxCellY = static_cast<int>(std::floor((position.y + maxDistance) / cellSize));

    const int itX = std::min(maxCellX - minCellX + 1, gridWidth);
    const int itY = std::min(maxCellY - minCellY + 1, gridHeight);

    // Ordinary distance from p to the interval [lo, hi] shifted by k*extent.
    // The minimum over the three torus copies is the toroidal distance.
    auto axisCellDist = [](float p, float lo, float hi, float extent) {
        auto distTo = [p](float l, float h) {
            return p < l ? l - p : (p > h ? p - h : 0.0f);
        };
        return std::min({distTo(lo - extent, hi - extent),
                         distTo(lo, hi),
                         distTo(lo + extent, hi + extent)});
    };

    for (int iy = 0; iy < itY; ++iy) {
        const int y = wrapCell(minCellY + iy, gridHeight);
        const float cellTop = static_cast<float>(y) * cellSize;
        const float cellBottom = cellTop + cellSize;
        for (int ix = 0; ix < itX; ++ix) {
            const int x = wrapCell(minCellX + ix, gridWidth);
            const int idx = y * gridWidth + x;

            // Skip cells whose closest point to `position` is already farther
            // than the best distance found so far - they cannot contain a
            // closer object. This prunes corner cells outside the search
            // circle and tightens as `best` improves. Distances are
            // toroidal so cells across an edge count as adjacent.
            const float cellLeft = static_cast<float>(x) * cellSize;
            const float cellRight = std::min(cellLeft + cellSize, width);
            const float cdx = axisCellDist(position.x, cellLeft, cellRight, width);
            const float cdy = axisCellDist(position.y, cellTop, std::min(cellBottom, height), height);
            if (cdx * cdx + cdy * cdy > bestDistSquared) {
                continue;
            }

            for (T* item : cells[idx]) {
                // Objects can die after rebuildGrid() ran, so re-check here:
                // a dead prey/plant must not be returned to a later query.
                if (!item->isAlive()) {
                    continue;
                }
                sf::Vector2f itemPos = item->getPosition();
                // Toroidal per-axis distance: the world wraps at its edges.
                float dx = std::fabs(itemPos.x - position.x);
                dx = std::min(dx, width - dx);
                float dy = std::fabs(itemPos.y - position.y);
                dy = std::min(dy, height - dy);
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