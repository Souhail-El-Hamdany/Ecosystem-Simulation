#pragma once

#include  "Organism.h"

class Predator;
class Vegetation;

class Prey : public Organism {
private:
	Predator* threat = nullptr;   // cached nearest predator (validated each tick)
	Vegetation* food = nullptr;   // cached nearest plant (validated each tick)
	int threatCooldown = 0;       // ticks until the next predator re-query
	int foodCooldown = 0;         // ticks until the next plant re-query

public:
	Prey(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy,
		 float metabolismRate, float reproductionRate, float reproductionThreshold,
		 float feedingRate, float detectionRange, std::mt19937& gen);

	Predator* getThreat() const { return threat; }
	void setThreat(Predator* t) { threat = t; }
	Vegetation* getFood() const { return food; }
	void setFood(Vegetation* f) { food = f; }
	int getThreatCooldown() const { return threatCooldown; }
	void setThreatCooldown(int ticks) { threatCooldown = ticks; }
	void updateThreatCooldown() { if (threatCooldown > 0) --threatCooldown; }
	int getFoodCooldown() const { return foodCooldown; }
	void setFoodCooldown(int ticks) { foodCooldown = ticks; }
	void updateFoodCooldown() { if (foodCooldown > 0) --foodCooldown; }

	void move(float deltaTime, sf::Vector2f direction) override;
};