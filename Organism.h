#pragma once

#include <random>
#include "Genome.h"
#include "EcosystemConfig.h"

// What the organism is doing this tick; drives stamina drain in
// Organism::updateStamina. Flee covers both prey flight and predator
// pursuit (the high-intensity tier).
enum class Effort { Rest, Wander, TargetFood, Flee };

class Organism {
protected:
	sf::Vector2f position;
	const Genome genome;

	float energy;
	float age;
	float stamina;
	bool resting;
	EcosystemConfig::StaminaParams staminaParams;
	bool movingToFood;
	bool alive;

	sf::Vector2f direction; // Direction of movement
	float directionChangeInterval; // Time interval after which the direction changes
	sf::Vector2f velocity; // Actual velocity (px/s), written by Ecosystem::moveWithTerrain

	std::mt19937& gen; // Shared random number generator (owned by Ecosystem)
	int sense_interval; // Time interval after which the organism senses its environment

public:
	Organism(sf::Vector2f position, float energy, const Genome& genome, std::mt19937& gen,
		int sense_interval, const EcosystemConfig::StaminaParams& staminaParams);

	virtual ~Organism() = default;

	void gainEnergy(float amount);
	void consumeEnergy(float amount);
	void updateAge(float deltaTime);
	void metabolize(float deltaTime);
	// Drains stamina by the effort's rate; at zero the organism rests
	// (no movement) and regenerates until resumeFraction of max.
	void updateStamina(float deltaTime, Effort effort);
	bool isResting() const { return resting; }
	float getStamina() const { return stamina; }

	bool isAlive() const;
	void die();
	sf::Vector2f getPosition() const;
	void setPosition(const sf::Vector2f& newPosition);
	float getEnergy() const;
	float getAge() const;
	const Genome& getGenome() const;
	void setDirection();
	sf::Vector2f getDirection() const;
	void setMovingToFood(bool movingToFood);
	bool isMovingToFood() const;
	float getDirectionChangeTimer() const;
	void updateDirectionChangeTimer(float deltaTime);
	void resetDirectionChangeTimer();
	int getSenseInterval() const { return sense_interval; }
	sf::Vector2f getVelocity() const { return velocity; }
	void setVelocity(const sf::Vector2f& newVelocity) { velocity = newVelocity; }
};
