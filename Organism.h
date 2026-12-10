#pragma once

#include <random>
#include <memory>
#include <vector>
#include <SFML/Graphics.hpp>

class Organism {
protected:
	sf::Vector2f position;

	float energy;
	float age;
	float maxAge;
	float speed;
	float maxEnergy;
	float metabolismRate; // Rate at which energy is consumed
	float reproductionRate; // Probability of reproducing
	float reproductionThreshold; // Energy level required for reproduction
	float reproductionCost; // Energy cost for reproduction
	float feedingRate; // Rate at which energy is gained from feeding
	float detectionRange;
	bool movingToFood;
	bool alive;

	sf::Vector2f direction; // Direction of movement
	float directionChangeInterval; // Time interval after which the direction changes

	std::mt19937& gen; // Shared random number generator (owned by Ecosystem)

public:
	Organism(sf::Vector2f position, float energy, float maxAge,
		 float speed, float maxEnergy, float metabolismRate,
		 float reproductionRate, float reproductionThreshold,
		 float reproductionCost, float feedingRate, float detectionRange, std::mt19937& gen);

	virtual ~Organism() = default;

	virtual void move(float deltaTime, sf::Vector2f direction) = 0;
	void gainEnergy(float amount);
	void consumeEnergy(float amount);
	void updateAge(float deltaTime);
	void metabolize(float deltaTime);

	bool isAlive() const;
	void die();
	sf::Vector2f getPosition() const;
	void setPosition(const sf::Vector2f& newPosition);
	float getEnergy() const;
	float getReproductionThreshold() const;
	float getMaxAge() const;
	float getSpeed() const;
	float getMaxEnergy() const;
	float getMetabolismRate() const;
	float getReproductionRate() const;
	float getReproductionCost() const;
	void setDirection();
	sf::Vector2f getDirection() const;
	void setMovingToFood(bool movingToFood);
	bool isMovingToFood() const;
	float getDetectionRange() const;
	float getFeedingRate() const;
	float getDirectionChangeTimer() const;
	void updateDirectionChangeTimer(float deltaTime);
	void resetDirectionChangeTimer();
};