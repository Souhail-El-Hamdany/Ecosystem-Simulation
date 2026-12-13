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

public:
    TerrainField(float worldWidth, float worldHeight, unsigned int seed);
    CellType GetTerrainType(sf::Vector2f position) const;
    bool isPassable(sf::Vector2f position) const;
    float GetEnergyBonus(CellType type) const;

    const std::vector<std::vector<CellType>>& GetTerrainMap() const { return terrainMap; }
    sf::Color GetTerrainColor(CellType type) const;
};
