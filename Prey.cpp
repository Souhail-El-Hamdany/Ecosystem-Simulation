#include "Prey.h"
#include <cmath>

Prey::Prey(sf::Vector2f position, float energy, const Genome& genome, std::mt19937& gen)
	: Organism(position, energy, genome, gen) {
}

void Prey::move(float deltaTime, sf::Vector2f direction) {
	float dx = direction.x;
	float dy = direction.y;

	position.x += dx * genome.speed * deltaTime;
	position.y += dy * genome.speed * deltaTime;
}