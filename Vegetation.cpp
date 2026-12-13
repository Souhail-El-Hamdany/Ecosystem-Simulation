#include "Vegetation.h"

Vegetation::Vegetation(sf::Vector2f position, float energy, float maxEnergy, float regenRate, float reproductionRate, float reproductionThreshold, int interval) 
	: position(position), energy(energy), maxEnergy(maxEnergy), regenRate(regenRate), reproductionRate(reproductionRate), reproductionThreshold(reproductionThreshold), age(0.0f), repro_interval(interval) { }

void Vegetation::regenerate(float deltaTime) {
	energy += regenRate * deltaTime;
	if (energy > maxEnergy) {
		energy = maxEnergy;
	}
	age += deltaTime;
};

void Vegetation::consume(float amount) {
	energy -= amount;
	if (energy < 0.0f) {
		energy = -1.0f;
	}
}

sf::Vector2f Vegetation::getPosition() const {
	return position;
}

float Vegetation::getEnergy() const {
	return energy;
}

float Vegetation::getReproductionRate() const {
	return reproductionRate;
}

float Vegetation::getReproductionThreshold() const {
	return reproductionThreshold;
}

float Vegetation::getFeedingRate() const {
	return 1.0f;
}

float Vegetation::getMaxEnergy() const {
	return maxEnergy;
}

float Vegetation::getRegenRate() const {
	return regenRate;
}

float Vegetation::getAge() const {
	return age;
}