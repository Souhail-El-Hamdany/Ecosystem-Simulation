#include "Ecosystem.h"
#include "Prey.h"
#include "Predator.h"
#include "Organism.h"

#include <random>

Ecosystem::Ecosystem(float height, float width) : height(height), width(width), gen(std::random_device{}()) {
}

void Ecosystem::addOrganism(std::unique_ptr<Organism> organism) {
	organisms.push_back(std::move(organism));
}

void Ecosystem::populate(int preyNum, int predatorNum) {
	std::uniform_real_distribution<float> posXDist(0.0f, width);
	std::uniform_real_distribution<float> posYDist(0.0f, height);

	for (int i = 0; i < preyNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		Prey* prey = new Prey(sf::Vector2f(x, y), 50.0f, 10.0f, 5.0f, 0.2f, 0.1f, 30.0f, 80.0f, gen);
		organisms.push_back(std::unique_ptr<Organism>(prey));
	}
	for (int i = 0; i < predatorNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		Predator* predator = new Predator(sf::Vector2f(x, y), 100.0f, 15.0f, 7.0f, 0.3f, 0.2f, 40.0f, 90.0f, gen);
		organisms.push_back(std::unique_ptr<Organism>(predator));
	}

}

void Ecosystem::handleBoundaries() {
	for (auto& organism : organisms) {
		sf::Vector2f pos = organism->getPosition();
		if (pos.x < 0) organism->setPosition(sf::Vector2f(width, pos.y));
		if (pos.x > width) organism->setPosition(sf::Vector2f(0, pos.y));
		if (pos.y < 0) organism->setPosition(sf::Vector2f(pos.x, height));
		if (pos.y > height) organism->setPosition(sf::Vector2f(pos.x, 0));
	}

}

void Ecosystem::update(float deltaTime) {
	for (auto& organism : organisms) {
		organism->move(deltaTime, organism->getDirection());
	}
	handleBoundaries();
}

const std::vector<std::unique_ptr<Organism>>& Ecosystem::getOrganisms() const {
	return organisms;
}