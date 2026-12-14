#include "TerrainField.h"
#include "EcosystemConfig.h"

#include <cmath>
#include <queue>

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
	componentMap.assign(rows * cols, -1);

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
	for (size_t i = 0; i < componentMap.size(); ++i) {
		if (componentMap[i] != -1) {
			continue;
		}
		if (terrainMap[i / cols][i % cols] == CellType::IMPASSABLE ||
			terrainMap[i / cols][i % cols] == CellType::WATER) {
			continue;
		}
		componentMap[i] = static_cast<int>(i);
		std::queue<int> queue;
		queue.push(static_cast<int>(i));
		while (!queue.empty()) {
			int current = queue.front();
			queue.pop();
			int x = current % cols;
			int y = current / cols;
			// Check neighbors
			for (int dy = -1; dy <= 1; ++dy) {
				for (int dx = -1; dx <= 1; ++dx) {
					if (dx == 0 && dy == 0) continue;
					int nx = (x + dx + cols) % cols;
					int ny = (y + dy + rows) % rows;
					int neighbor = ny * cols + nx;
					if (componentMap[neighbor] == -1 && 
						terrainMap[ny][nx] != CellType::IMPASSABLE && 
						terrainMap[ny][nx] != CellType::WATER) {
						componentMap[neighbor] = static_cast<int>(i);
						queue.push(neighbor);
					}
				}
			}
		}
	}
}

CellType TerrainField::GetTerrainType(sf::Vector2f position) const {
	const int x = wrappedCellIndex(position.x, cellSize, cols);
	const int y = wrappedCellIndex(position.y, cellSize, rows);
	return terrainMap[y][x];
}

int TerrainField::getCellIndex(sf::Vector2f position) const {
	const int x = wrappedCellIndex(position.x, cellSize, cols);
	const int y = wrappedCellIndex(position.y, cellSize, rows);
	return y * cols + x;
}

int TerrainField::getCellCount() const {
	return cols * rows;
}

bool TerrainField::isPassable(sf::Vector2f position) const {
	const CellType type = GetTerrainType(position);
	return type != CellType::IMPASSABLE && type != CellType::WATER;
}

int TerrainField::getComponent(int index) const {
	return componentMap[index];
}

bool TerrainField::isReachable(sf::Vector2f position, sf::Vector2f target) const {
	const int ca = getComponent(getCellIndex(position));
	const int cb = getComponent(getCellIndex(target));
	return ca != -1 && ca == cb;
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
