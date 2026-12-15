#include "Organism.h"

#include <algorithm>

Organism::Organism(sf::Vector2f position, float energy, const Genome& genome, std::mt19937& gen,
	int sense_interval, const EcosystemConfig::StaminaParams& staminaParams)
	: position(position), genome(genome), energy(energy), age(0.0f),
	  stamina(staminaParams.max), resting(false), staminaParams(staminaParams),
	  movingToFood(false), alive(true),
	  direction({0.0f, 0.0f}), directionChangeInterval(3.0f), velocity({0.0f, 0.0f}),
	  sense_interval(sense_interval), gen(gen) {
}

void Organism::gainEnergy(float amount) {
	if (alive) {
		energy += amount;
		if (energy > genome.maxEnergy) {
			energy = genome.maxEnergy;
		}
	}
}

void Organism::consumeEnergy(float amount) {
	if (alive) {
		energy -= amount;
		if (energy <= 0) {
			energy = 0;
			alive = false;
		}
	}
}

void Organism::updateAge(float deltaTime) {
	if (alive) {
		age += deltaTime;
		if (age >= genome.maxAge) {
			alive = false;
		}
	}
}

void Organism::updateStamina(float deltaTime, Effort effort) {
	if (resting) {
		// Resting ignores the current effort and regenerates until the
		// resume threshold, then returns to normal drain behavior.
		stamina = std::min(staminaParams.max, stamina + staminaParams.regen * deltaTime);
		if (stamina >= staminaParams.max * staminaParams.resumeFraction) {
			resting = false;
		}
		return;
	}

	float drain = 0.0f;
	switch (effort) {
		case Effort::Wander:
			drain = staminaParams.drainWandering;
			break;
		case Effort::TargetFood:
			drain = staminaParams.drainSearching;
			break;
		case Effort::Flee:
			drain = staminaParams.drainFleeing;
			break;
		case Effort::Rest:
			break;
	}
	stamina = std::max(0.0f, stamina - drain * deltaTime);
	if (stamina <= 0.0f) {
		resting = true;
	}
}

sf::Vector2f Organism::getPosition() const {
	return position;
}

float Organism::getEnergy() const {
	return energy;
}

float Organism::getAge() const {
	return age;
}

void Organism::setDirection() {
	std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
	float dx = dist(gen); // Random value between -1 and 1
	float dy = dist(gen); // Random value between -1 and 1

	float length = std::sqrt(dx * dx + dy * dy);
	if (length > 0.0f) {
		direction = sf::Vector2f(dx / length, dy / length); // normalize the direction vector
	}
}

void Organism::setPosition(const sf::Vector2f& newPosition) {
	position = newPosition;
}

sf::Vector2f Organism::getDirection() const {
	return direction;
}

void Organism::metabolize(float deltaTime) {
	if (alive) {
		consumeEnergy(genome.metabolismRate * deltaTime);
	}
}

void Organism::setMovingToFood(bool movingTF) {
	movingToFood = movingTF;
}

bool Organism::isMovingToFood() const {
	return movingToFood;
}

void Organism::die() {
	alive = false;
}

const Genome& Organism::getGenome() const {
	return genome;
}

bool Organism::isAlive() const {
	return alive;
}

float Organism::getDirectionChangeTimer() const {
	return directionChangeInterval;
}

void Organism::updateDirectionChangeTimer(float deltaTime) {
	directionChangeInterval -= deltaTime;
}

void Organism::resetDirectionChangeTimer() {
	directionChangeInterval = 3.0f;
}