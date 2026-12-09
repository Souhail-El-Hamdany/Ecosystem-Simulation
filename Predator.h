#pragma once

#include "Organism.h"

class Predator : public Organism {
private:
	float huntingSuccessRate; // Probability of successfully catching prey

public:
	Predator(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy, float metabolismRate,
		float reproductionRate, float detectionRange, float huntingSuccessRate, float reproductionThreshold, float feedingRate, std::mt19937& gen);
	float getHuntingSuccessRate() const;
	void move(float deltaTime, sf::Vector2f direction) override;
};