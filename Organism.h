#pragma once

#include <SFML/graphics.hpp>

class Organism {
protected:
	sf::Vector2f position;

	float energy;
	float age;
	float maxAge;
	float speed;
	float maxEnergy;
	bool alive;

public:
	Organism(sf::Vector2f position, float energy, float maxAge, float speed);

	virtual ~Organism() = default;

	virtual void move(float deltaTime) = 0;
	void changeEnergy(float amount);
	void ageOneYear();
	bool isAlive() const;
	sf::Vector2f getPosition() const;
	float getEnergy() const;
};