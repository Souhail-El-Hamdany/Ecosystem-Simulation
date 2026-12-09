#pragma once

#include  "Organism.h"

class Prey : public Organism {

public:
	Prey(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy,
		 float metabolismRate, float reproductionRate, float reproductionThreshold,
		 float feedingRate, float detectionRange, std::mt19937& gen);

	void move(float deltaTime, sf::Vector2f direction) override;
};