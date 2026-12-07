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
	bool alive;

	sf::Vector2f direction; // Direction of movement
	float directionChangeInterval; // Time interval after which the direction changes

	std::mt19937 gen; // Random number generator for direction changes

public:
	Organism(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy, std::mt19937 gen);

	virtual ~Organism() = default;

	virtual void move(float deltaTime, sf::Vector2f direction) = 0;
	void changeEnergy(float amount);
	void ageOneYear();
	bool isAlive() const;
	sf::Vector2f getPosition() const;
	void setPosition(const sf::Vector2f& newPosition);
	float getEnergy() const;
	void setDirection();
	sf::Vector2f getDirection() const;
};