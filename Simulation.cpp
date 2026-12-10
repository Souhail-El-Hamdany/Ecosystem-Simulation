#include "Simulation.h"
#include "EcosystemConfig.h"
#include <string>
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif

namespace {
std::string logFilePath() {
#ifdef _WIN32
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH) > 0) {
        std::string dir(exePath);
        dir = dir.substr(0, dir.find_last_of("\\/"));
        return dir + "\\" + EcosystemConfig::DATA_LOG_FILE;
    }
#endif
    return EcosystemConfig::DATA_LOG_FILE;
}
}

Simulation::Simulation(float timeScale, sf::Clock clock)
    : ecosystem(400.0, 400.0), timeScale(timeScale), clock(clock), logger() {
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
            if (simTime - lastLogTime >= 1.0f) {
                lastLogTime = simTime;
                EcosystemStats stats = ecosystem.getStats();
                int preyCount = stats.preyCount;
                int predatorCount = stats.predatorCount;
                int plantCount = stats.vegetationCount;
                float avgPreyEnergy = stats.avgPreyEnergy;
                float avgPredatorEnergy = stats.avgPredatorEnergy;
                SimSnapshot snapshot{simTime, preyCount, predatorCount, plantCount, avgPreyEnergy, avgPredatorEnergy};
                logger.logSnapshot(snapshot);
            }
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
    simTime = 0.0f;
    lastLogTime = 0.0f;
    accumulator = 0.0f;
    logger = DataLogger{};
    logger.open(logFilePath());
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

void Simulation::save() {
    const std::string path = logFilePath();
    logger.save(path);
    std::cout << "Data saved to " << path << std::endl;
}