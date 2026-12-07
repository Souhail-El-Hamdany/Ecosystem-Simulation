#pragma once

#include  "Organism.h"

class Prey : public Organism {
	float reproductionRate; // probability of reproducing
	float reproductionEnergyThreshold; // Minimum energy required to reproduce
	float detectionRange; // Range within which the prey can detect predators

public:
	Prey(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy, float reproductionRate, float reproductionEnergyThreshold, float detectionRange, std::mt19937& gen);

	void move(float deltaTime, sf::Vector2f direction) override;
};