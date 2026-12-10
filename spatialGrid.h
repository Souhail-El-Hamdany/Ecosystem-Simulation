#pragma once

#include <memory>
#include <vector>
#include <SFML/Graphics.hpp>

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
    void forEachInRadius(sf::Vector2f position, float radius, Func&& func) const;

    // pointer to closest object within maxDistance, or nullptr if none
    T* nearest(sf::Vector2f position, float maxDistance) const;
};
