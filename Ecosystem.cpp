#include <SFML/Graphics.hpp>
#include "Ecosystem.h"
#include "Prey.h"
#include "Predator.h"
#include "Organism.h"
#include "Vegetation.h"

#include <random>
#include <algorithm>
#include <cmath>
#include <iostream>

Ecosystem::Ecosystem(float height, float width) : height(height), width(width), gen(std::random_device{}()) {
}

void Ecosystem::addOrganism(std::unique_ptr<Organism> organism) {
	organisms.push_back(std::move(organism));
	if (dynamic_cast<Prey*>(organism.get())) {
		stats.preyCount++;
	}
	else if (dynamic_cast<Predator*>(organism.get())) {
		stats.predatorCount++;
	}
}

void Ecosystem::addPlant(std::unique_ptr<Vegetation> plant) {
	plants.push_back(std::move(plant));
	stats.vegetationCount++;
}

void Ecosystem::populate(int preyNum, int predatorNum, int vegetationNum) {
	std::uniform_real_distribution<float> posXDist(0.0f, width);
	std::uniform_real_distribution<float> posYDist(0.0f, height);

	for (int i = 0; i < preyNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		sf::Vector2f position(x, y);
		float  energy = 20.0f; // Initial energy for prey
		float maxAge = 10.0f; // Maximum age for prey
		float speed = 5.0f; // Speed for prey
		float maxEnergy = 100.0f; // Maximum energy for prey
		float metabolismRate = 1.0f; // Metabolism rate for prey
		float reproductionRate = 0.1f; // Reproduction rate for prey
		float reproductionThreshold = 40.0f; // Minimum energy required for reproduction
		float feedingRate = 0.5f; // Feeding rate for prey
		float detectionRange = 80.0f; // Detection range for prey
		Prey* prey = new Prey(position, energy, maxAge, speed, maxEnergy, metabolismRate,
			 reproductionRate, reproductionThreshold, feedingRate, detectionRange, gen);
		organisms.push_back(std::unique_ptr<Organism>(prey));
	}
	for (int i = 0; i < predatorNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		sf::Vector2f position(x, y);
		float  energy = 60.0f; // Initial energy for predator
		float maxAge = 15.0f; // Maximum age for predator
		float speed = 7.0f; // Speed for predator
		float maxEnergy = 200.0f; // Maximum energy for predator
		float metabolismRate = 5.0f; // Metabolism rate for predator
		float reproductionRate = 0.1f; // Reproduction rate for predator
		float reproductionThreshold = 70.0f; // Minimum energy required for reproduction
		float huntingRange = 10.0f; // Detection range for predator hunting
		float feedingRate = 0.8f; // Feeding rate for predator
		float detectionRange = 90.0f; // Detection range for predator
		float huntingSuccessRate = 0.3f; // Hunting success rate for predator
		Predator* predator = new Predator(position, energy, maxAge, speed, maxEnergy,
			 metabolismRate, reproductionRate, huntingRange, huntingSuccessRate, reproductionThreshold, feedingRate, gen);
		organisms.push_back(std::unique_ptr<Organism>(predator));
	}

	for (int i = 0; i < vegetationNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		sf::Vector2f position(x, y);
		float energy = 25.0f;
		float maxEnergy = 40.0f;
		float regenRate = 10.0f;
		float reproductionRate = 0.2f;
		float reproductionThreshold = 50.0f;
		Vegetation* plant = new Vegetation(position, energy, maxEnergy, regenRate, reproductionRate, reproductionThreshold);
		plants.push_back(std::unique_ptr<Vegetation>(plant));
	}
	stats.vegetationCount = vegetationNum;
	stats.preyCount = preyNum;
	stats.predatorCount = predatorNum;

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
	std::vector<Organism*> toReproduce;
	for (auto& organism : organisms) {
		if (!organism->isAlive()) {
			std::cout << "Organism died" << std::endl;
			if (auto* prey = dynamic_cast<Prey*>(organism.get())) {
				stats.preyCount--;
			}
			else if (auto* predator = dynamic_cast<Predator*>(organism.get())) {
				stats.predatorCount--;
			}
			continue;
		}
		organism->metabolize(deltaTime);
		if (organism->getEnergy() <= 0.1f) {
			organism->die();
			continue;
		}
		if (organism->getEnergy() <= organism->getReproductionThreshold()) {
				if (auto* prey = dynamic_cast<Prey*>(organism.get())) {
					Vegetation* closestPlant = findNearestFood(*prey);
					if (closestPlant) {
						sf::Vector2f target_pos = closestPlant->getPosition();
						float distanceToTarget = std::sqrt(std::pow(target_pos.x - prey->getPosition().x, 2) + std::pow(target_pos.y - prey->getPosition().y, 2));
						if (distanceToTarget <= 1.0f) {
							handlePreyVegetationInteraction(*prey, *closestPlant);
							std::cout << "Prey ate vegetation" << std::endl;
							continue;
						}
						prey->move(deltaTime, target_pos);
						prey->setMovingToFood(true);
					}
					else {
						// No food found, move randomly
						// TODO: only change direction (randomly) after a specific interval
						prey->setDirection();
						prey->move(deltaTime, prey->getDirection());
						prey->setMovingToFood(false);
					}
				}
				else if (auto* predator = dynamic_cast<Predator*>(organism.get())) {
					Prey* closestPrey = findNearestPrey(*predator);
					if (closestPrey) {
						sf::Vector2f target_pos = closestPrey->getPosition();
						float distanceToTarget = std::sqrt(std::pow(target_pos.x - predator->getPosition().x, 2) + std::pow(target_pos.y - predator->getPosition().y, 2));
						if (distanceToTarget <= 1.0f) {
							handlePredatorPreyInteraction(*predator, *closestPrey);
							continue;
						}
						predator->move(deltaTime, target_pos);
						predator->setMovingToFood(true);
					}
					else {
						// No prey found, move randomly
						predator->setDirection();
						predator->move(deltaTime, predator->getDirection());
						predator->setMovingToFood(false);
					}
				}
			}
		else {
			std::bernoulli_distribution reproduceDist(organism->getReproductionRate());
			if (reproduceDist(gen)) {
				toReproduce.push_back(organism.get());
			}
		}
	}
	for (auto* organism : toReproduce) {
		reproduce(*organism);
	}
	organisms.erase(std::remove_if(organisms.begin(), organisms.end(),
		[](const std::unique_ptr<Organism>& org) {
			return !org->isAlive();
		}), organisms.end());
	plants.erase(std::remove_if(plants.begin(), plants.end(),
		[](const std::unique_ptr<Vegetation>& plant) {
			return plant->getEnergy() <= 0.0f;
		}), plants.end());
	for (auto& plant : plants) {
		plant->regenerate(deltaTime);
	}
	plantSpawning();
	handleBoundaries();
}

const std::vector<std::unique_ptr<Organism>>& Ecosystem::getOrganisms() const {
	return organisms;
}

Vegetation* Ecosystem::findNearestFood(Prey& prey) {
	Vegetation* closestPlant = nullptr;
	for (auto& plant : plants) {
		float x = plant->getPosition().x;
		float y = plant->getPosition().y;
		float distance = std::sqrt((x - prey.getPosition().x) * (x - prey.getPosition().x) + (y - prey.getPosition().y) * (y - prey.getPosition().y));
		if (distance > prey.getDetectionRange()) {
			continue;
		}
		if (closestPlant == nullptr) {
			closestPlant = plant.get();
		}
		else {
			if (distance < std::sqrt((closestPlant->getPosition().x - prey.getPosition().x) * (closestPlant->getPosition().x - prey.getPosition().x) + (closestPlant->getPosition().y - prey.getPosition().y) * (closestPlant->getPosition().y - prey.getPosition().y))) {
				closestPlant = plant.get();
			}
		}
	}
	prey.setMovingToFood(closestPlant != nullptr);
	return closestPlant;
}

Prey* Ecosystem::findNearestPrey(Predator& predator) {
	Prey* closestPrey = nullptr;
	float predatorX = predator.getPosition().x;
	float predatorY = predator.getPosition().y;
	for (auto& organism: organisms) {
		if (auto* prey = dynamic_cast<Prey*>(organism.get())) {
			float x = prey->getPosition().x;
			float y = prey->getPosition().y;
			float distance = std::sqrt((x - predator.getPosition().x) * (x - predator.getPosition().x) + (y - predator.getPosition().y) * (y - predator.getPosition().y));
			if (distance > predator.getDetectionRange()) {
				continue;
			}
			if (closestPrey == nullptr) {
				closestPrey = prey;
			}
			else {
				float closestDistance = std::sqrt((closestPrey->getPosition().x - predatorX) * (closestPrey->getPosition().x - predatorX) + (closestPrey->getPosition().y - predatorY) * (closestPrey->getPosition().y - predatorY));
				if (distance < closestDistance) {
					closestPrey = prey;
				}
			}
		}
	}
	predator.setMovingToFood(closestPrey != nullptr);
	return closestPrey;
}

void Ecosystem::handlePreyVegetationInteraction(Prey& prey, Vegetation& vegetation) {
	prey.gainEnergy(vegetation.getEnergy() * prey.getFeedingRate());
	vegetation.consume(vegetation.getEnergy());
	stats.vegetationCount--;
	std::cout << "Prey ate vegetation, energy: " << vegetation.getEnergy() << std::endl;
}

void Ecosystem::handlePredatorPreyInteraction(Predator& predator, Prey& prey) {
	predator.gainEnergy(prey.getEnergy() * predator.getFeedingRate());
	prey.die();
	std::cout << "Prey eaten by predator, energy: " << predator.getEnergy() << std::endl;
}

void Ecosystem::reproduce(Organism& organism) {
	sf::Vector2f position = organism.getPosition();
	if (auto* prey = dynamic_cast<Prey*>(&organism)) {
		organisms.push_back(std::make_unique<Prey>(position, prey->getEnergy(), prey->getMaxAge(),
			prey->getSpeed(), prey->getMaxEnergy(), prey->getMetabolismRate(),
			prey->getReproductionRate(), prey->getReproductionThreshold(),
			prey->getFeedingRate(), prey->getDetectionRange(), gen));
		prey->consumeEnergy(prey->getReproductionThreshold());
		stats.preyCount++;
	}
	else if (auto* predator = dynamic_cast<Predator*>(&organism)) {
		organisms.push_back(std::make_unique<Predator>(position, predator->getEnergy(), predator->getMaxAge(),
			predator->getSpeed(), predator->getMaxEnergy(), predator->getMetabolismRate(),
			predator->getReproductionRate(), predator->getDetectionRange(), predator->getHuntingSuccessRate(),
			predator->getReproductionThreshold(), predator->getFeedingRate(), gen));
		predator->consumeEnergy(predator->getReproductionThreshold());
		stats.predatorCount++;
	}
	std::cout << "Organism reproduced" << std::endl;
}

void Ecosystem::plantSpawning() {
	const std::size_t originalPlantCount = plants.size();
	for (std::size_t i = 0; i < originalPlantCount; ++i) {
		const auto& plant = plants[i];
		float repThreshold = plant->getReproductionThreshold();
		if (plant->getEnergy() > repThreshold) {
			float probability = std::uniform_real_distribution<float>(0.0f, 1.0f)(gen);
			if (probability < plant->getReproductionRate()) {
				plant->consume(repThreshold);
				sf::Vector2f position = plant->getPosition();
				float dx = std::uniform_real_distribution<float>(-1.0f, 1.0f)(gen);
				float dy = std::uniform_real_distribution<float>(-1.0f, 1.0f)(gen);
				sf::Vector2f newPosition = position + sf::Vector2f(dx, dy);
				float starting_energy = 1.0f;
				plants.push_back(std::make_unique<Vegetation>(newPosition, starting_energy, plant->getMaxEnergy(), plant->getRegenRate(), plant->getReproductionRate(), repThreshold));
			}
		}
	}
}

EcosystemStats Ecosystem::getStats() const {
	return stats;
}

void Ecosystem::calculateAvgs() {
	for (const auto& organism : organisms) {
		if (auto* prey = dynamic_cast<Prey*>(organism.get())) {
			stats.avgPreyEnergy += prey->getEnergy();
		}
		else if (auto* predator = dynamic_cast<Predator*>(organism.get())) {
			stats.avgPredatorEnergy += predator->getEnergy();
		}
	}
	stats.avgPreyEnergy /= stats.preyCount;
	stats.avgPredatorEnergy /= stats.predatorCount;
}