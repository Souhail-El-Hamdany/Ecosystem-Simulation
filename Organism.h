#pragma once

#include <random>
#include "Genome.h"

class Organism {
protected:
	sf::Vector2f position;
	const Genome genome;

	float energy;
	float age;
	bool movingToFood;
	bool alive;

	sf::Vector2f direction; // Direction of movement
	float directionChangeInterval; // Time interval after which the direction changes

	std::mt19937& gen; // Shared random number generator (owned by Ecosystem)
	int sense_interval; // Time interval after which the organism senses its environment

public:
	Organism(sf::Vector2f position, float energy, const Genome& genome, std::mt19937& gen, int sense_interval);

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
};