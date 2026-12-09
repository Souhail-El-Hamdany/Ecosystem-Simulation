#include <SFML/Graphics.hpp>
#include <iostream>

#include "Ecosystem.h"



int main() {
	Ecosystem ecosys(1000.0f, 700.0f);

	ecosys.populate(1000, 100, 1000); // Populate with 1 prey and 1 predator and 1 plant

	for (int i = 0; i < 100; ++i) { // Simulate 10 time steps
		ecosys.update(1.0f); // Update the ecosystem with a deltaTime of 1.0f
		EcosystemStats stats = ecosys.getStats();
		std::cout << "Preys: " << stats.preyCount << std::endl;
		std::cout << "Predators: " << stats.predatorCount << std::endl;
		std::cout << "Plants: " << stats.vegetationCount << std::endl;
		if (i % 10 == 0) {
			std::cout << "Avg Prey Energy: " << stats.avgPreyEnergy << std::endl;
			std::cout << "Avg Predator Energy: " << stats.avgPredatorEnergy << std::endl;
		}
	}
	return 0;
}