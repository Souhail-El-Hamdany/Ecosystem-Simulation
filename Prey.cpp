#include "Prey.h"

Prey::Prey(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy, float reproductionRate, float reproductionEnergyThreshold, float detectionRange, std::mt19937& gen)
	: Organism(position, energy, maxAge, speed, maxEnergy, gen), reproductionRate(reproductionRate), reproductionEnergyThreshold(reproductionEnergyThreshold), detectionRange(detectionRange) {
}

void Prey::move(float deltaTime, sf::Vector2f direction) {
	float dx = direction.x;
	float dy = direction.y;

	position.x += dx * speed * deltaTime;
	position.y += dy * speed * deltaTime;
}