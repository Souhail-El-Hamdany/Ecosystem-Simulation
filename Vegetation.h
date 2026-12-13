#pragma once

#include <SFML/Graphics.hpp>

class Vegetation {
private:
	sf::Vector2f position;
	float energy;
	float maxEnergy;
	float regenRate;
	float reproductionRate;
	float reproductionThreshold;
	float age;

	int repro_interval;

public:
	Vegetation(sf::Vector2f position, float energy, float maxEnergy, float regenRate, float reproductionRate, float reproductionThreshold, int interval);

	void regenerate(float deltaTime);
	void consume(float amount);

	sf::Vector2f getPosition() const;
	float getEnergy() const;
	bool isAlive() const { return energy > 0.0f; }

	float getReproductionRate() const;
	float getReproductionThreshold() const;
	float getFeedingRate() const;
	float getMaxEnergy() const;
	float getRegenRate() const;
	float getAge() const;
	// Phase slot (0..PLANT_REPRO_INTERVAL_TICKS-1) on which this plant
	// is eligible to bud; spreads budding rolls across every tick.
	int getReproductionIntervalTicks() const { return repro_interval; }
};
