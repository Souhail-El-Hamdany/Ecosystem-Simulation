#pragma once

#include "Organism.h"

class Prey;

class Predator : public Organism {
private:
	float huntingSuccessRate; // Probability of successfully catching prey
	Prey* quarry = nullptr;   // cached nearest prey (validated each tick)
	int quarryCooldown = 0;   // ticks until the next prey re-query

public:
	Predator(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy, float metabolismRate,
		float reproductionRate, float detectionRange, float huntingSuccessRate, float reproductionThreshold, float feedingRate, std::mt19937& gen);
	float getHuntingSuccessRate() const;
	Prey* getQuarry() const { return quarry; }
	void setQuarry(Prey* p) { quarry = p; }
	int getQuarryCooldown() const { return quarryCooldown; }
	void setQuarryCooldown(int ticks) { quarryCooldown = ticks; }
	void updateQuarryCooldown() { if (quarryCooldown > 0) --quarryCooldown; }
	void move(float deltaTime, sf::Vector2f direction) override;
};