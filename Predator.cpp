#include "Predator.h"

Predator::Predator(sf::Vector2f position, float energy, const Genome& genome, std::mt19937& gen)
	: Organism(position, energy, genome, gen) {
}

void Predator::move(float deltaTime, sf::Vector2f direction) {
	float dx = direction.x;
	float dy = direction.y;

	position.x += dx * genome.speed * deltaTime;
	position.y += dy * genome.speed * deltaTime;
}

float Predator::getHuntingSuccessRate() const {
	return genome.huntingSuccessRate;
}