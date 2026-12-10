#include "Organism.h"

Organism::Organism(sf::Vector2f position, float energy, float maxAge, float speed, float maxEnergy,
	 float metabolismRate, float reproductionRate, float reproductionThreshold, float reproductionCost,
	 float feedingRate, float detectionRange, std::mt19937& gen)
	: position(position), energy(energy), age(0.0f), maxAge(maxAge), speed(speed), maxEnergy(maxEnergy),
	 metabolismRate(metabolismRate), reproductionRate(reproductionRate), reproductionThreshold(reproductionThreshold),
	 reproductionCost(reproductionCost), feedingRate(feedingRate), detectionRange(detectionRange), movingToFood(false), alive(true),
	 direction({0.0f, 0.0f}), directionChangeInterval(2.0f), gen(gen) {
}

void Organism::gainEnergy(float amount) {
	if (alive) {
		energy += amount;
		if (energy > maxEnergy) {
			energy = maxEnergy;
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
		consumeEnergy(metabolismRate * deltaTime);
	}
}

void Organism::setMovingToFood(bool movingTF) {
	movingToFood = movingTF;
}

bool Organism::isMovingToFood() const {
	return movingToFood;
}

float Organism::getReproductionThreshold() const {
	return reproductionThreshold;
}

void Organism::die() {
	alive = false;
}

float Organism::getDetectionRange() const {
	return detectionRange;
}

float Organism::getFeedingRate() const {
	return feedingRate;
}

float Organism::getMaxAge() const {
	return maxAge;
}

float Organism::getSpeed() const {
	return speed;
}

float Organism::getMaxEnergy() const {
	return maxEnergy;
}

float Organism::getMetabolismRate() const {
	return metabolismRate;
}

float Organism::getReproductionRate() const {
	return reproductionRate;
}

float Organism::getReproductionCost() const {
	return reproductionCost;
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