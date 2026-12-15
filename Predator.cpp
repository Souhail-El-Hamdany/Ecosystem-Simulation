#include "Predator.h"
#include "EcosystemConfig.h"

Predator::Predator(sf::Vector2f position, float energy, const Genome& genome, std::mt19937& gen)
	: Organism(position, energy, genome, gen,
		std::uniform_int_distribution<int>(EcosystemConfig::SENSE_INTERVAL_TICKS, EcosystemConfig::SENSE_INTERVAL_MAX_TICKS)(gen),
		EcosystemConfig::PREDATOR_STAMINA) {
	// Random initial phase spreads the first quarry query across the
	// organism's sense interval instead of the whole population querying
	// the grid in lockstep.
	quarryCooldown = std::uniform_int_distribution<int>(0, getSenseInterval() - 1)(gen);
}

float Predator::getHuntingSuccessRate() const {
	return genome.huntingSuccessRate;
}
