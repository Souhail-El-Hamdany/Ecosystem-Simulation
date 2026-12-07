#include "Organism.h"

Organism::Organism(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy, std::mt19937 gen)
	: position(position), energy(energy), age(0.0f), maxAge(maxAge), speed(speed), maxEnergy(maxEnergy), alive(true), direction({0.0f, 0.0f}), directionChangeInterval(2.0f), gen(gen) {
}

void Organism::changeEnergy(float amount) {
	if (alive) {
		energy += amount;
		if (energy <= 0) {
			alive = false;
		}
		if (energy > maxEnergy) {
			energy = maxEnergy;
		}
	}
}

void Organism::ageOneYear() {
	if (alive) {
		age++;
		if (age >= maxAge) {
			alive = false;
		}
	}
}

sf::Vector2f Organism::getPosition() const {
	return position;
}

float Organism::getEnergy() const {
	return energy;
}

void Organism::setDirection() {
	float dx = static_cast<float>(gen() % 200 - 100) / 100.0f; // Random value between -1 and 1
	float dy = static_cast<float>(gen() % 200 - 100) / 100.0f; // Random value between -1 and 1

	direction = sf::Vector2f(dx / std::sqrt(dx * dx + dy * dy), dy / std::sqrt(dx * dx + dy * dy)); // normalize the direction vector
}

void Organism::setPosition(const sf::Vector2f& newPosition) {
	position = newPosition;
}

sf::Vector2f Organism::getDirection() const {
	return direction;
}