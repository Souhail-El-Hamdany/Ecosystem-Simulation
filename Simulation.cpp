#include "Simulation.h"
#include "EcosystemConfig.h"

Simulation::Simulation(float timeScale, sf::Clock clock)
    : ecosystem(400.0, 400.0), timeScale(timeScale), clock(clock) {
}

void Simulation::update() {
    // Update simulation logic
    float frameTime = clock.restart().asSeconds();
    accumulator += frameTime * timeScale;

    if (accumulator > maxAccumulator) {
        accumulator = maxAccumulator;
    }

    while (accumulator >= fixedTimestep) {
        accumulator -= fixedTimestep;
        if (isRunning) {
            // Fixed timestep update
            simTime += fixedTimestep;

            // Update ecosystem
            ecosystem.update(fixedTimestep);
        }
    }
}

void Simulation::setTimeScale(float scale) {
    timeScale = scale;
}

void Simulation::togglePause() {
    isRunning = !isRunning;
}

void Simulation::startSim() {
    ecosystem.populate(EcosystemConfig::PREY_COUNT, EcosystemConfig::PREDATOR_COUNT, EcosystemConfig::PLANT_COUNT);
}

EcosystemStats Simulation::getStats() const {
    return ecosystem.getStats();
}

std::pair<std::vector<sf::Vector2f>, std::vector<sf::Vector2f>> Simulation::getPositions() const {
    return ecosystem.getPositions();
}

std::vector<sf::Vector2f> Simulation::getPlantPositions() const {
    return ecosystem.getPlantPositions();
}