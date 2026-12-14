#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <random>

enum class CellType { WATER, FERTILE, NORMAL, IMPASSABLE };

class TerrainField {
private:
    int cols = 0;
    int rows = 0;
    float cellSize = 0.0f;
    float worldWidth = 0.0f;
    float worldHeight = 0.0f;
    std::vector<std::vector<CellType>> terrainMap;
    std::vector<int> componentMap;

public:
    TerrainField(float worldWidth, float worldHeight, unsigned int seed);
    CellType GetTerrainType(sf::Vector2f position) const;
    bool isPassable(sf::Vector2f position) const;
    float GetEnergyBonus(CellType type) const;
    // Flat index (row * cols + col) of the terrain cell containing position.
    // Wraps toroidally like GetTerrainType, so any coordinate is valid.
    int getCellIndex(sf::Vector2f position) const;
    int getCellCount() const;
    int getComponent(int index) const;
    bool isReachable(sf::Vector2f a, sf::Vector2f b) const;

    const std::vector<std::vector<CellType>>& GetTerrainMap() const { return terrainMap; }
    sf::Color GetTerrainColor(CellType type) const;
};
