#pragma once

#include <vector>
#include "Organism.h"

class Ecosystem {
private:
	std::vector<std::unique_ptr<Organism>> organisms; // Vector to hold all organisms in the ecosystem

	float height; // Height of the ecosystem
	float width; // Width of the ecosystem

	std::mt19937 gen; // Random number generator for creating organisms at random positions

public:
	Ecosystem(float height, float width);

	void addOrganism(std::unique_ptr<Organism> organism); // Method to add an organism to the ecosystem
	void populate(int preyNum, int predatorNum); // Method to populate the ecosystem with organisms initially
	void update(float deltaTime); // Method to update the state of the ecosystem over time
	void handleBoundaries(); // Method to handle organisms reaching the boundaries of the ecosystem
	const std::vector<std::unique_ptr<Organism>>& getOrganisms() const; // Method to get the vector of organisms
};
