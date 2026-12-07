#include <SFML/Graphics.hpp>
#include <iostream>

#include "Predator.h"
#include "Prey.h"



int main() {
	// Example usage of the Prey class
	sf::Vector2f initialPosition(100.0f, 100.0f);
	float initialEnergy = 50.0f;
	float maxAge = 10.0f;
	float speed = 5.0f;
	float reproductionRate = 0.2f; // 20% chance to reproduce
	float reproductionEnergyThreshold = 30.0f; // Minimum energy required to reproduce
	float detectionRange = 50.0f; // Range within which the prey can detect predators
	Prey prey(initialPosition, initialEnergy, maxAge, speed, reproductionRate, reproductionEnergyThreshold, detectionRange);
	float initialPredatorEnergy = 60.0f;
	float huntingRange = 30.0f; // Range within which the predator can detect prey
	float huntingSuccessRate = 0.7f; // 70% chance of successfully catching prey
	Predator predator(initialPosition, initialPredatorEnergy, maxAge, speed, huntingRange, huntingSuccessRate, reproductionEnergyThreshold);
	// Simulate movement for a certain duration
	float deltaTime = 0.1f; // Time step for simulation
	for (int i = 0; i < 100; ++i) {
		prey.move(deltaTime);
		predator.move(deltaTime);
		// Output the new position of the prey
		std::cout << "Prey Position: (" << prey.getPosition().x << ", " << prey.getPosition().y << ")\n";
		// Output the new position of the predator
		std::cout << "Predator Position: (" << predator.getPosition().x << ", " << predator.getPosition().y << ")\n";
	}
	return 0;
}