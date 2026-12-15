#pragma once

#include <vector>
#include <memory>
#include "Organism.h"
#include "Vegetation.h"
#include "Prey.h"
#include "Predator.h"
#include "EcosystemStats.h"
#include "spatialGrid.h"
#include "TerrainField.h"
#include <SFML/Graphics.hpp>

namespace SelfTest {
	int runAll();
	void testCachedTargetsImpl();
}

class Ecosystem {
private:
	std::mt19937 gen; // Shared random number generator (referenced by all organisms)

	std::vector<std::unique_ptr<Prey>> prey; // Prey organisms (typed to avoid runtime casts)
	std::vector<std::unique_ptr<Predator>> predators; // Predator organisms
	std::vector<std::unique_ptr<Vegetation>> plants; // Vector to hold all plants
	// Per-terrain-cell plant counts, rebuilt each update before budding.
	// Enforces PLANT_MAX_PER_CELL as a soft local carrying capacity.
	std::vector<int> plantCellCounts;

	// Corpses are kept for one extra frame so cached target pointers held by
	// organisms can be validated (isAlive/getEnergy) before the objects are
	// actually destroyed. Cleared at the start of each cleanup pass.
	std::vector<std::unique_ptr<Organism>> graveyard;
	std::vector<std::unique_ptr<Vegetation>> plantGraveyard;

	// Reusable per-frame scratch buffers. Cleared (not reallocated) at the
	// top of update() so their capacity is retained between frames.
	std::vector<Prey*> toReproducePrey;
	std::vector<Predator*> toReproducePredators;

	// Tick counter staggering the plant budding sweep; reset in populate()
	// so restarts replay identically.
	int plantReproPhase = 0;

	SpatialGrid<Vegetation> plantGrid;
	SpatialGrid<Prey> preyGrid;
	SpatialGrid<Predator> predatorGrid;

	float height; // Height of the ecosystem
	float width; // Width of the ecosystem

	// Moves an organism one step along direction, but only onto passable
	// terrain. Falls back to axis-separated slides, then stays in place.
	void moveWithTerrain(Organism& organism, sf::Vector2f direction, float deltaTime);

	// Sense -> decide -> execute for one organism. Kept separate from the
	// lifecycle steps in update() so no behavioral branch can skip them.
	void updatePreyBehavior(Prey& prey, float deltaTime);
	void updatePredatorBehavior(Predator& predator, float deltaTime);

	TerrainField terrain; // Static world terrain (water/fertile/normal/impassable cells)

	EcosystemStats stats{};

	// SelfTest inspects internals (organism vectors, cached targets) to
	// verify grid/sensing consistency; not part of the simulation API.
	friend void SelfTest::testCachedTargetsImpl();
public:
	Ecosystem(float height, float width, unsigned int seed);

	void setSeed(unsigned int seed); // Resets the shared RNG (used on restart)
	void populate(int preyNum, int predatorNum, int vegetationNum); // Method to populate the ecosystem with organisms and vegetation initially
	void update(float deltaTime); // Method to update the state of the ecosystem over time
	void handleBoundaries(); // Method to handle organisms reaching the boundaries of the ecosystem

	// Cached-target sensing: re-queries the spatial grid every
	// SENSE_INTERVAL_TICKS ticks, or immediately when the cached target dies.
	Predator* senseThreat(Prey& prey);
	Vegetation* senseFood(Prey& prey);
	Prey* senseQuarry(Predator& predator);
	void handlePredatorPreyInteraction(Predator& predator, Prey& prey);
	void handlePreyVegetationInteraction(Prey& prey, Vegetation& vegetation);

	void reproduce(Prey& prey);
	void reproduce(Predator& predator);
	void reproduce(Vegetation& plant);
	void plantSpawning(float deltaTime);
	void spontaneousSpawning(float deltaTime);

	// Cheap read of counters/last-computed avgs; call calculateAvgs()
	// explicitly first if fresh per-trait means/stddevs are needed.
	const EcosystemStats& getStats() const;
	const TerrainField& getTerrain() const { return terrain; }
	void calculateAvgs();
	
	// Fills caller-provided buffers with current positions so the renderer
	// can reuse its own storage instead of allocating vectors each frame.
	void getPositions(std::vector<sf::Vector2f>& predatorPositions, std::vector<sf::Vector2f>& preyPositions) const;
	void getPlantPositions(std::vector<sf::Vector2f>& positions) const;
	void getColors(std::vector<sf::Color>& predatorColors, std::vector<sf::Color>& preyColors) const;
	void getSize(std::vector<float>& predatorSizes, std::vector<float>& preySizes) const;
};

