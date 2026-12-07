#pragma once

#include "Organism.h"

class Predator : public Organism {
private:
	float huntingRange; // Range within which the predator can detect prey
	float huntingSuccessRate; // Probability of successfully catching prey
	float reproductionEnergyThreshold; // Minimum energy required to reproduce

public:
	Predator(sf::Vector2f position, float energy, float maxAge, float speed, float huntingRange, float huntingSuccessRate, float reproductionEnergyThreshold);
	void move(float deltaTime) override;
};