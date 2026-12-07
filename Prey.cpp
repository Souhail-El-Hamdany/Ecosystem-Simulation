#include "Prey.h"

Prey::Prey(sf::Vector2f position, float energy, float maxAge, float speed, float reproductionRate, float reproductionEnergyThreshold, float detectionRange)
	: Organism(position, energy, maxAge, speed), reproductionRate(reproductionRate), reproductionEnergyThreshold(reproductionEnergyThreshold), detectionRange(detectionRange) {
}

void Prey::move(float deltaTime) {
	float dx = static_cast<float>(rand()) / RAND_MAX * 2 - 1;
	float dy = static_cast<float>(rand()) / RAND_MAX * 2 - 1; // Random value between -1 and 1

	position.x += dx * speed * deltaTime;
	position.y += dy * speed * deltaTime;
}