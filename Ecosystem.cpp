#include <SFML/Graphics.hpp>
#include "Ecosystem.h"
#include "Prey.h"
#include "Predator.h"
#include "Organism.h"
#include "Vegetation.h"
#include "EcosystemConfig.h"

#include <random>
#include <algorithm>
#include <cmath>

Ecosystem::Ecosystem(float height, float width) 
	: height(height), width(width), plantGrid(width, height, 100.0f), preyGrid(width, height, 100.0f), gen(std::random_device{}()) {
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

	namespace cfg = EcosystemConfig;
	for (int i = 0; i < preyNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		sf::Vector2f position(x, y);
		Prey* prey = new Prey(position, cfg::PREY_INIT_ENERGY, cfg::MAX_AGE, cfg::PREY_SPEED, cfg::PREY_MAX_ENERGY, cfg::PREY_METABOLISM,
			 cfg::PREY_REPRO_RATE, cfg::PREY_REPRO_THRESHOLD, cfg::PREY_FEEDING_RATE, cfg::PREY_DETECTION_RANGE, gen);
		organisms.push_back(std::unique_ptr<Organism>(prey));
	}
	for (int i = 0; i < predatorNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		sf::Vector2f position(x, y);
		Predator* predator = new Predator(position, cfg::PREDATOR_INIT_ENERGY, cfg::MAX_AGE, cfg::PREDATOR_SPEED, cfg::PREDATOR_MAX_ENERGY,
			 cfg::PREDATOR_METABOLISM, cfg::PREDATOR_REPRO_RATE, cfg::PREDATOR_DETECTION_RANGE, cfg::PREDATOR_HUNTING_SUCCESS,
			 cfg::PREDATOR_REPRO_THRESHOLD, cfg::PREDATOR_FEEDING_RATE, gen);
		organisms.push_back(std::unique_ptr<Organism>(predator));
	}

	for (int i = 0; i < vegetationNum; ++i) {
		float x = posXDist(gen);
		float y = posYDist(gen);
		sf::Vector2f position(x, y);
		Vegetation* plant = new Vegetation(position, cfg::PLANT_INIT_ENERGY, cfg::PLANT_MAX_ENERGY, cfg::PLANT_REGEN_RATE, cfg::PLANT_REPRO_RATE, cfg::PLANT_REPRO_THRESHOLD);
		plants.push_back(std::unique_ptr<Vegetation>(plant));
	}
	stats.vegetationCount = vegetationNum;
	stats.preyCount = preyNum;
	stats.predatorCount = predatorNum;

}

void Ecosystem::handleBoundaries() {
	for (auto& organism : organisms) {
		sf::Vector2f pos = organism->getPosition();
		float wrappedX = std::fmod(pos.x, width);
		if (wrappedX < 0) wrappedX += width;
		float wrappedY = std::fmod(pos.y, height);
		if (wrappedY < 0) wrappedY += height;
		if (wrappedX != pos.x || wrappedY != pos.y) {
			organism->setPosition(sf::Vector2f(wrappedX, wrappedY));
		}
	}

}

void Ecosystem::update(float deltaTime) {
	std::vector<Organism*> toReproduce;

	// Rebuild spatial grids once per frame, before any organism moves.
	// Newborns/deaths from this frame won't appear in the grids until next frame.
	std::vector<Vegetation*> alivePlants;
	for (auto& plant : plants) {
		if (plant->getEnergy() > 0.0f) alivePlants.push_back(plant.get());
	}
	std::vector<Prey*> alivePrey;
	for (auto& org : organisms) {
		if (auto* prey = dynamic_cast<Prey*>(org.get())) {
			if (prey->isAlive()) alivePrey.push_back(prey);
		}
	}
	plantGrid.rebuildGrid(alivePlants);
	preyGrid.rebuildGrid(alivePrey);

	for (auto& organism : organisms) {
		if (!organism->isAlive()) {
			continue;
		}
		organism->metabolize(deltaTime);
		if (organism->getEnergy() <= 0.1f) {
			organism->die();
			continue;
		}
		if (auto* prey = dynamic_cast<Prey*>(organism.get())) {
			Vegetation* closestPlant = findNearestFood(*prey);
			if (closestPlant) {
				sf::Vector2f target_pos = closestPlant->getPosition();
				double distanceToTarget = std::sqrt(std::pow(target_pos.x - prey->getPosition().x, 2) + std::pow(target_pos.y - prey->getPosition().y, 2));
				if (distanceToTarget <= 1.0) {
					handlePreyVegetationInteraction(*prey, *closestPlant);
					continue;
				}
				sf::Vector2f direction = target_pos - prey->getPosition();
				float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
				if (length > 0.0f) {
					direction /= length;
				}
				prey->move(deltaTime, direction);
				prey->setMovingToFood(true);
			}
			else {
				// No food found, move randomly
				// TODO: only change direction (randomly) after a specific interval
				if (prey->getDirectionChangeTimer() <= 0.0f) {
					prey->setDirection();
					prey->resetDirectionChangeTimer();
				}
				else {
					prey->updateDirectionChangeTimer(deltaTime);
				}
				prey->move(deltaTime, prey->getDirection());
				prey->setMovingToFood(false);
			}
		}
		else if (auto* predator = dynamic_cast<Predator*>(organism.get())) {
			Prey* closestPrey = findNearestPrey(*predator);
			if (closestPrey) {
				sf::Vector2f target_pos = closestPrey->getPosition();
				double distanceToTarget = std::sqrt(std::pow(target_pos.x - predator->getPosition().x, 2) + std::pow(target_pos.y - predator->getPosition().y, 2));
				if (distanceToTarget <= 1.0) {
					handlePredatorPreyInteraction(*predator, *closestPrey);
					continue;
				}
				sf::Vector2f direction = target_pos - predator->getPosition();
				float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
				if (length > 0.0f) {
					direction /= length;
				}
				predator->move(deltaTime, direction);
				predator->setMovingToFood(true);
			}
			else {
				// No prey found, move randomly
				if (predator->getDirectionChangeTimer() <= 0.0f) {
					predator->setDirection();
					predator->resetDirectionChangeTimer();
				}
				else {
					predator->updateDirectionChangeTimer(deltaTime);
				}
				predator->move(deltaTime, predator->getDirection());
				predator->setMovingToFood(false);
			}
		}

		if (organism->getEnergy() > organism->getReproductionThreshold()) {
			float probability = std::uniform_real_distribution<float>(0.0f, 1.0f)(gen);
			if (probability < organism->getReproductionRate() * deltaTime) {
				toReproduce.push_back(organism.get());
			}
		}
	}
	for (auto* organism : toReproduce) {
		reproduce(*organism);
	}
	int deaths = 0;
	int preyDeaths = 0;
	int predatorDeaths = 0;
	organisms.erase(std::remove_if(organisms.begin(), organisms.end(),
		[&](const std::unique_ptr<Organism>& org) {
			if (org->isAlive()) {
				return false;
			}
			++deaths;
			if (dynamic_cast<Prey*>(org.get())) {
				++preyDeaths;
			}
			else if (dynamic_cast<Predator*>(org.get())) {
				++predatorDeaths;
			}
			return true;
		}), organisms.end());
	stats.deaths += deaths;
	stats.preyCount -= preyDeaths;
	stats.predatorCount -= predatorDeaths;
	plants.erase(std::remove_if(plants.begin(), plants.end(),
		[](const std::unique_ptr<Vegetation>& plant) {
			return plant->getEnergy() <= 0.0f;
		}), plants.end());
	for (auto& plant : plants) {
		plant->regenerate(deltaTime);
	}
	plantSpawning(deltaTime);
	handleBoundaries();
	stats.vegetationCount = static_cast<int>(plants.size());
	calculateAvgs();
}

const std::vector<std::unique_ptr<Organism>>& Ecosystem::getOrganisms() const {
	return organisms;
}

Vegetation* Ecosystem::findNearestFood(Prey& prey) {
    Vegetation* nearest = plantGrid.nearest(prey.getPosition(), prey.getDetectionRange());
    prey.setMovingToFood(nearest != nullptr);
    return nearest;
}

Prey* Ecosystem::findNearestPrey(Predator& predator) {
	Prey* closestPrey = preyGrid.nearest(predator.getPosition(), predator.getDetectionRange());
	predator.setMovingToFood(closestPrey != nullptr);
	return closestPrey;
}

void Ecosystem::handlePreyVegetationInteraction(Prey& prey, Vegetation& vegetation) {
	prey.gainEnergy(vegetation.getEnergy() * prey.getFeedingRate());
	vegetation.consume(vegetation.getEnergy());
}

void Ecosystem::handlePredatorPreyInteraction(Predator& predator, Prey& prey) {
	std::bernoulli_distribution successDist(predator.getHuntingSuccessRate());
	if (successDist(gen)) {
		predator.gainEnergy(prey.getEnergy() * predator.getFeedingRate());
		prey.die();
	}
}

void Ecosystem::reproduce(Organism& organism) {
	sf::Vector2f position = organism.getPosition();
	// Offspring start with a fraction of the reproduction threshold and the
	// parent pays the same amount, keeping the energy economy balanced.
	float offspringEnergy = organism.getReproductionThreshold() * EcosystemConfig::OFFSPRING_ENERGY_FRACTION;
	organism.consumeEnergy(offspringEnergy);
	if (auto* prey = dynamic_cast<Prey*>(&organism)) {
		organisms.push_back(std::make_unique<Prey>(position, offspringEnergy, prey->getMaxAge(),
			prey->getSpeed(), prey->getMaxEnergy(), prey->getMetabolismRate(),
			prey->getReproductionRate(), prey->getReproductionThreshold(),
			prey->getFeedingRate(), prey->getDetectionRange(), gen));
		stats.preyCount++;
	}
	else if (auto* predator = dynamic_cast<Predator*>(&organism)) {
		organisms.push_back(std::make_unique<Predator>(position, offspringEnergy, predator->getMaxAge(),
			predator->getSpeed(), predator->getMaxEnergy(), predator->getMetabolismRate(),
			predator->getReproductionRate(), predator->getDetectionRange(), predator->getHuntingSuccessRate(),
			predator->getReproductionThreshold(), predator->getFeedingRate(), gen));
		stats.predatorCount++;
	}
	stats.births++;
}

void Ecosystem::plantSpawning(float deltaTime) {
	namespace cfg = EcosystemConfig;
	const std::size_t originalPlantCount = plants.size();
	for (std::size_t i = 0; i < originalPlantCount && plants.size() < cfg::PLANT_MAX_COUNT; ++i) {
		const auto& plant = plants[i];
		float repThreshold = plant->getReproductionThreshold();
		if (plant->getEnergy() > repThreshold) {
			float probability = std::uniform_real_distribution<float>(0.0f, 1.0f)(gen);
			if (probability < plant->getReproductionRate() * deltaTime) {
				plant->consume(repThreshold);
				sf::Vector2f position = plant->getPosition();
				float dx = std::uniform_real_distribution<float>(-cfg::PLANT_SPAWN_RADIUS, cfg::PLANT_SPAWN_RADIUS)(gen);
				float dy = std::uniform_real_distribution<float>(-cfg::PLANT_SPAWN_RADIUS, cfg::PLANT_SPAWN_RADIUS)(gen);
				sf::Vector2f newPosition = position + sf::Vector2f(dx, dy);
				if (newPosition.x < 0.0f) newPosition.x += width;
				else if (newPosition.x > width) newPosition.x -= width;
				if (newPosition.y < 0.0f) newPosition.y += height;
				else if (newPosition.y > height) newPosition.y -= height;
				plants.push_back(std::make_unique<Vegetation>(newPosition, cfg::PLANT_CHILD_ENERGY, plant->getMaxEnergy(), plant->getRegenRate(), plant->getReproductionRate(), repThreshold));
			}
		}
	}
}

EcosystemStats Ecosystem::getStats() const {
	return stats;
}

void Ecosystem::calculateAvgs() {
	stats.avgPreyEnergy = 0.0f;
	stats.avgPredatorEnergy = 0.0f;
	int preyCount = 0;
	int predatorCount = 0;
	for (const auto& organism : organisms) {
		if (auto* prey = dynamic_cast<Prey*>(organism.get())) {
			stats.avgPreyEnergy += prey->getEnergy();
			++preyCount;
		}
		else if (auto* predator = dynamic_cast<Predator*>(organism.get())) {
			stats.avgPredatorEnergy += predator->getEnergy();
			++predatorCount;
		}
	}
	if (preyCount > 0) {
		stats.avgPreyEnergy /= preyCount;
	}
	if (predatorCount > 0) {
		stats.avgPredatorEnergy /= predatorCount;
	}
}

std::pair<std::vector<sf::Vector2f>, std::vector<sf::Vector2f>> Ecosystem::getPositions() const {
    std::vector<sf::Vector2f> predatorPositions;
    std::vector<sf::Vector2f> preyPositions;
    for (const auto& organism : organisms) {
        if (auto* predator = dynamic_cast<Predator*>(organism.get())) {
            predatorPositions.push_back(predator->getPosition());
        }
        else if (auto* prey = dynamic_cast<Prey*>(organism.get())) {
            preyPositions.push_back(prey->getPosition());
        }
    }
    return std::make_pair(predatorPositions, preyPositions);
}

std::vector<sf::Vector2f> Ecosystem::getPlantPositions() const {
    std::vector<sf::Vector2f> positions;
    for (const auto& plant : plants) {
        positions.push_back(plant->getPosition());
    }
    return positions;
}
