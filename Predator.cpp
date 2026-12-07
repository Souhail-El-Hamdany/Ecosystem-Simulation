#include "Predator.h"

Predator::Predator(sf::Vector2f position, float energy, float maxAge, float speed, float huntingRange, float huntingSuccessRate, float reproductionEnergyThreshold)
	: Organism(position, energy, maxAge, speed), huntingRange(huntingRange), huntingSuccessRate(huntingSuccessRate), reproductionEnergyThreshold(reproductionEnergyThreshold) {
}

void Predator::move(float deltaTime) {
	float dx = static_cast<float>(rand()) / RAND_MAX * 2 - 1;
	float dy = static_cast<float>(rand()) / RAND_MAX * 2 - 1; // Random value between -1 and 1
	position.x += dx * speed * deltaTime;
	position.y += dy * speed * deltaTime;
}