#include "Simulation.h"

Simulation::Simulation(float timeScale, sf::Clock clock)
    : ecosystem(1000.0f, 700.0f), timeScale(timeScale), clock(clock) {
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
    ecosystem.populate(1000, 1000, 1000);
}

EcosystemStats Simulation::getStats() const {
    return ecosystem.getStats();
}