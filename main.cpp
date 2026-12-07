#include <SFML/Graphics.hpp>
#include <iostream>

#include "Ecosystem.h"



int main() {
	Ecosystem ecosys(1000.0f, 700.0f);

	ecosys.populate(100, 20); // Populate with 100 prey and 20 predators

	for (auto& organism : ecosys.getOrganisms()) {
		sf::Vector2f pos = organism->getPosition();
		std::cout << "Organism at position: (" << pos.x << ", " << pos.y << ")\n";
	}

	for (int i = 0; i < 10; ++i) { // Simulate 10 time steps
		ecosys.update(1.0f); // Update the ecosystem with a deltaTime of 1.0f
		std::cout << "After update " << i + 1 << ":\n";
		for (auto& organism : ecosys.getOrganisms()) {
			sf::Vector2f pos = organism->getPosition();
			std::cout << "Organism at position: (" << pos.x << ", " << pos.y << ")\n";
		}
	}
}