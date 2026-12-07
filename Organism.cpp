#include "Organism.h"

Organism::Organism(sf::Vector2f position, float energy, float maxAge, float speed)
	: position(position), energy(energy), age(0.0f), maxAge(maxAge), speed(speed), alive(true) {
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