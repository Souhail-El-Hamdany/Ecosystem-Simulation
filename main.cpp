#include <SFML/Graphics.hpp>
#include <SFML/System/Sleep.hpp>
#include <iostream>
#include "Simulation.h"



int main() {
	sf::Clock clock;
	Simulation sim(1.0f, clock);

	sim.startSim();
	for (int i = 0; i < 600; ++i) {
		sim.update();
		std::cout << "Frame " << i << std::endl;
		sf::sleep(sf::milliseconds(16)); // let real time pass so the fixed timestep accumulator advances
		if (i % 100 == 0) {
			EcosystemStats stats = sim.getStats();
			std::cout << "Average Prey Energy: " << stats.avgPreyEnergy << std::endl;
			std::cout << "Average Predator Energy: " << stats.avgPredatorEnergy << std::endl;
			std::cout << "Preys: " << stats.preyCount << std::endl;
			std::cout << "Predators: " << stats.predatorCount << std::endl;
			std::cout << "Vegetation: " << stats.vegetationCount << std::endl;
		}
	}
	return 0;
} 