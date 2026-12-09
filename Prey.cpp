#include "Prey.h"
#include <cmath>

Prey::Prey(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy,
	float metabolismRate, float reproductionRate, float reproductionThreshold,
	float feedingRate, float detectionRange, std::mt19937& gen)
	: Organism(position, energy, maxAge, speed, maxEnergy, metabolismRate, reproductionRate, reproductionThreshold,
	 0.0f, feedingRate, detectionRange, gen) {
}

void Prey::move(float deltaTime, sf::Vector2f direction) {
	float norm = std::sqrt(direction.x * direction.x + direction.y * direction.y); // Normalize direction to avoid speeding up
	float dx = direction.x / norm;
	float dy = direction.y / norm;

	position.x += dx * speed * deltaTime;
	position.y += dy * speed * deltaTime;
}