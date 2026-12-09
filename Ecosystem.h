#pragma once

#include <vector>
#include <memory>
#include "Organism.h"
#include "Vegetation.h"
#include "Prey.h"
#include "Predator.h"
#include "EcosystemStats.h"
#include "spatialGrid.h"
#include <SFML/graphics.hpp>

class Ecosystem {
private:
	std::vector<std::unique_ptr<Organism>> organisms; // Vector to hold all organisms in the ecosystem
	std::vector<std::unique_ptr<Vegetation>> plants; // Vector to hold all plants
	
	SpatialGrid<Vegetation> plantGrid;
	SpatialGrid<Prey> preyGrid;

	float height; // Height of the ecosystem
	float width; // Width of the ecosystem

	std::mt19937 gen; // Random number generator for creating organisms at random positions

	EcosystemStats stats{};
public:
	Ecosystem(float height, float width);

	void addOrganism(std::unique_ptr<Organism> organism); // Method to add an organism to the ecosystem
	void addPlant(std::unique_ptr<Vegetation> plant); // Method to add a plant to the ecosystem
	void populate(int preyNum, int predatorNum, int vegetationNum); // Method to populate the ecosystem with organisms and vegetation initially
	void update(float deltaTime); // Method to update the state of the ecosystem over time
	void handleBoundaries(); // Method to handle organisms reaching the boundaries of the ecosystem
	const std::vector<std::unique_ptr<Organism>>& getOrganisms() const; // Method to get the vector of organisms

	Vegetation* findNearestFood(Prey& prey);
	Prey* findNearestPrey(Predator& predator);
	void handlePredatorPreyInteraction(Predator& predator, Prey& prey);
	void handlePreyVegetationInteraction(Prey& prey, Vegetation& vegetation);

	void reproduce(Organism& organism);
	void plantSpawning(float deltaTime);

	EcosystemStats getStats() const;
	void calculateAvgs();
	
	std::pair<std::vector<sf::Vector2f>, std::vector<sf::Vector2f>> getPositions() const;
	std::vector<sf::Vector2f> getPlantPositions() const;
};

