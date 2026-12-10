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

public:
	Vegetation(sf::Vector2f position, float energy, float maxEnergy, float regenRate, float reproductionRate, float reproductionThreshold);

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
};