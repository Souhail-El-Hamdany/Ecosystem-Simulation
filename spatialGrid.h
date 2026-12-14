#pragma once

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>
#include <SFML/Graphics.hpp>

namespace spatial_grid_detail {
// Wraps a possibly out-of-range cell coordinate onto the torus.
inline int wrapCellIndex(int v, int n) {
	int r = v % n;
	return r < 0 ? r + n : r;
}
}

template<typename T>
class SpatialGrid {
private:
    std::vector<std::vector<T*>> cells; // cells[row * gridWidth + col]
    float cellSize;
    float width;
    float height;
    int gridWidth;
    int gridHeight;

    int cellX(float x) const;
    int cellY(float y) const;
    int cellIndex(sf::Vector2f pos) const;
public:
    SpatialGrid(float width, float height, float cellSize);

    // Rebuilds the grid from owned objects, skipping dead ones (isAlive()).
    void rebuildGrid(const std::vector<std::unique_ptr<T>>& objects);
    void clear();

    template<typename Func>
    void forEachInRadius(sf::Vector2f position, float radius, Func&& func) const {
        forEachInRadius(position, radius,
            [](const T*) { return true; }, std::forward<Func>(func));
    }

    // Predicate overload: accept(item) filters candidates before func runs.
    // Defined in the header so callers can pass arbitrary lambdas.
    template<typename Pred, typename Func>
    void forEachInRadius(sf::Vector2f position, float radius, Pred accept, Func&& func) const {
        // Cells overlapped by the search square, in unwrapped cell coordinates.
        // Indices wrap on use so the query sees across opposite grid edges,
        // matching the wraparound world boundaries.
        const int minCellX = static_cast<int>(std::floor((position.x - radius) / cellSize));
        const int maxCellX = static_cast<int>(std::floor((position.x + radius) / cellSize));
        const int minCellY = static_cast<int>(std::floor((position.y - radius) / cellSize));
        const int maxCellY = static_cast<int>(std::floor((position.y + radius) / cellSize));

        const int itX = std::min(maxCellX - minCellX + 1, gridWidth);
        const int itY = std::min(maxCellY - minCellY + 1, gridHeight);
        const float radiusSq = radius * radius;

        for (int iy = 0; iy < itY; ++iy) {
            const int y = spatial_grid_detail::wrapCellIndex(minCellY + iy, gridHeight);
            for (int ix = 0; ix < itX; ++ix) {
                const int x = spatial_grid_detail::wrapCellIndex(minCellX + ix, gridWidth);
                const int idx = y * gridWidth + x;
                for (T* obj : cells[idx]) {
                    if (!obj->isAlive() || !accept(obj)) {
                        continue;
                    }
                    // Cell overlap is a square; cull items outside the actual
                    // radius. Toroidal per-axis distance matches nearest().
                    const sf::Vector2f itemPos = obj->getPosition();
                    float dx = std::fabs(itemPos.x - position.x);
                    dx = std::min(dx, width - dx);
                    float dy = std::fabs(itemPos.y - position.y);
                    dy = std::min(dy, height - dy);
                    if (dx * dx + dy * dy > radiusSq) {
                        continue;
                    }
                    func(obj);
                }
            }
        }
    }

    // pointer to closest object within maxDistance, or nullptr if none
    T* nearest(sf::Vector2f position, float maxDistance) const {
        return nearest(position, maxDistance, [](const T*) { return true; });
    }

    // Predicate overload: accept(item) skips candidates (e.g. unreachable
    // targets). Defined in the header so callers can pass arbitrary lambdas.
    template<typename Pred>
    T* nearest(sf::Vector2f position, float maxDistance, Pred accept) const {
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
            const int y = spatial_grid_detail::wrapCellIndex(minCellY + iy, gridHeight);
            const float cellTop = static_cast<float>(y) * cellSize;
            const float cellBottom = cellTop + cellSize;
            for (int ix = 0; ix < itX; ++ix) {
                const int x = spatial_grid_detail::wrapCellIndex(minCellX + ix, gridWidth);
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
                    if (!item->isAlive() || !accept(item)) {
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
};
