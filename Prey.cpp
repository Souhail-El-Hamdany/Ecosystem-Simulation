#include "Prey.h"
#include "EcosystemConfig.h"
#include <cmath>

Prey::Prey(sf::Vector2f position, float energy, const Genome& genome, std::mt19937& gen)
	: Organism(position, energy, genome, gen,
		std::uniform_int_distribution<int>(EcosystemConfig::SENSE_INTERVAL_TICKS, EcosystemConfig::SENSE_INTERVAL_MAX_TICKS)(gen)) {
	// Random initial phases spread each organism's first threat/food queries
	// across its sense interval instead of the whole population querying
	// the grids in lockstep.
	threatCooldown = std::uniform_int_distribution<int>(0, getSenseInterval() - 1)(gen);
	foodCooldown = std::uniform_int_distribution<int>(0, getSenseInterval() - 1)(gen);
}

void Prey::move(float deltaTime, sf::Vector2f direction) {
	float dx = direction.x;
	float dy = direction.y;

	position.x += dx * genome.speed * deltaTime;
	position.y += dy * genome.speed * deltaTime;
}
