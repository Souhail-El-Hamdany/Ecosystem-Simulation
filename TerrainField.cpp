#include "TerrainField.h"
#include "EcosystemConfig.h"

#include <cmath>

namespace {
// Cell index for a world coordinate. Wraps like the world does, so any
// position (including out-of-bounds spawn offsets and negatives) maps to a
// valid cell.
int wrappedCellIndex(float coord, float cellSize, int count) {
	int idx = static_cast<int>(std::floor(coord / cellSize));
	idx %= count;
	if (idx < 0) idx += count;
	return idx;
}
}

TerrainField::TerrainField(float worldWidth, float worldHeight, unsigned int seed)
	: cols(static_cast<int>(worldWidth / EcosystemConfig::TERRAIN_CELL_SIZE)),
	  rows(static_cast<int>(worldHeight / EcosystemConfig::TERRAIN_CELL_SIZE)),
	  cellSize(EcosystemConfig::TERRAIN_CELL_SIZE),
	  worldWidth(worldWidth), worldHeight(worldHeight) {
	// Own RNG stream: world generation must not consume numbers from the
	// simulation's shared generator (that would shift every downstream roll).
	std::mt19937 rng(seed);
	terrainMap.assign(rows, std::vector<CellType>(cols));

	namespace cfg = EcosystemConfig;
	const float waterCut = cfg::TERRAIN_WATER_FRACTION;
	const float fertileCut = waterCut + cfg::TERRAIN_FERTILE_FRACTION;
	const float normalCut = fertileCut + cfg::TERRAIN_NORMAL_FRACTION;
	std::uniform_real_distribution<float> roll(0.0f, 1.0f);
	for (int y = 0; y < rows; ++y) {
		for (int x = 0; x < cols; ++x) {
			const float r = roll(rng);
			if (r < waterCut) {
				terrainMap[y][x] = CellType::WATER;
			}
			else if (r < fertileCut) {
				terrainMap[y][x] = CellType::FERTILE;
			}
			else if (r < normalCut) {
				terrainMap[y][x] = CellType::NORMAL;
			}
			else {
				terrainMap[y][x] = CellType::IMPASSABLE;
			}
		}
	}
}

CellType TerrainField::GetTerrainType(sf::Vector2f position) const {
	const int x = wrappedCellIndex(position.x, cellSize, cols);
	const int y = wrappedCellIndex(position.y, cellSize, rows);
	return terrainMap[y][x];
}

bool TerrainField::isPassable(sf::Vector2f position) const {
	const CellType type = GetTerrainType(position);
	return type != CellType::IMPASSABLE && type != CellType::WATER;
}

float TerrainField::GetEnergyBonus(CellType type) const {
	switch (type) {
		case CellType::WATER:
			return EcosystemConfig::TERRAIN_WATER_ENERGY_BONUS;
		case CellType::FERTILE:
			return EcosystemConfig::TERRAIN_FERTILE_ENERGY_BONUS;
		case CellType::NORMAL:
			return EcosystemConfig::TERRAIN_NORMAL_ENERGY_BONUS;
		case CellType::IMPASSABLE:
			return EcosystemConfig::TERRAIN_IMPASSABLE_ENERGY_BONUS;
		default:
			return 0.0f;
	}
}

sf::Color TerrainField::GetTerrainColor(CellType type) const {
	// Semi-transparent so the terrain reads as a backdrop, not a cover.
	switch (type) {
		case CellType::WATER:
			return sf::Color(30, 90, 240, 180);
		case CellType::FERTILE:
			return sf::Color(40, 200, 60, 110);
		case CellType::NORMAL:
			return sf::Color(190, 170, 60, 90);
		case CellType::IMPASSABLE:
			return sf::Color(90, 90, 90, 130);
		default:
			return sf::Color::Transparent;
	}
}
