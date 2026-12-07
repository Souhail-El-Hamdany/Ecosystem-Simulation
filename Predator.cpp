#include "Predator.h"

Predator::Predator(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy, float huntingRange, float huntingSuccessRate, float reproductionEnergyThreshold, std::mt19937& gen)
	: Organism(position, energy, maxAge, speed, maxEnergy, gen), huntingRange(huntingRange), huntingSuccessRate(huntingSuccessRate), reproductionEnergyThreshold(reproductionEnergyThreshold) {
}

void Predator::move(float deltaTime, sf::Vector2f direction) {
	float dx = direction.x;
	float dy = direction.y;

	position.x += dx * speed * deltaTime;
	position.y += dy * speed * deltaTime;
}