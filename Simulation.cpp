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
    : ecosystem(800.0, 800.0, EcosystemConfig::SIMULATION_SEED), timeScale(timeScale), clock(clock), logger() {
}

void Simulation::stepFixed() {
    simTime += fixedTimestep;
    // Update ecosystem first so the snapshot below reflects the
    // state at simTime, not the previous tick's.
    ecosystem.update(fixedTimestep);
    if (simTime - lastLogTime >= 1.0f) {
        lastLogTime = simTime;
        // Per-trait means/stddevs are only consumed by the CSV snapshot;
        // compute them here (once per sim-second) rather than every tick.
        ecosystem.calculateAvgs();
        EcosystemStats stats = ecosystem.getStats();
        int preyCount = stats.preyCount;
        int predatorCount = stats.predatorCount;
        int plantCount = stats.vegetationCount;
        float avgPreyEnergy = stats.avgPreyEnergy;
        float avgPredatorEnergy = stats.avgPredatorEnergy;
        Genome avgPreyGenome = stats.avgPreyGenome;
        Genome avgPredatorGenome = stats.avgPredatorGenome;
        SimSnapshot snapshot{simTime, preyCount, predatorCount, plantCount, avgPreyEnergy, avgPredatorEnergy, avgPreyGenome, avgPredatorGenome,
            stats.stddevPrey, stats.stddevPredator};
        logger.logSnapshot(snapshot);
    }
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
            stepFixed();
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
    startSim(EcosystemConfig::SIMULATION_SEED, "");
}

void Simulation::startSim(unsigned int seed, const std::string& csvPath) {
    simTime = 0.0f;
    lastLogTime = 0.0f;
    accumulator = 0.0f;
    logger = DataLogger{};
    logger.open(csvPath.empty() ? logFilePath() : csvPath);
    ecosystem.setSeed(seed);
    ecosystem.populate(EcosystemConfig::PREY_COUNT, EcosystemConfig::PREDATOR_COUNT, EcosystemConfig::PLANT_COUNT);
}

EcosystemStats Simulation::getStats() const {
    return ecosystem.getStats();
}

void Simulation::getPositions(std::vector<sf::Vector2f>& predatorPositions, std::vector<sf::Vector2f>& preyPositions) const {
    ecosystem.getPositions(predatorPositions, preyPositions);
}

void Simulation::getPlantPositions(std::vector<sf::Vector2f>& positions) const {
    ecosystem.getPlantPositions(positions);
}

void Simulation::getColors(std::vector<sf::Color>& predatorColors, std::vector<sf::Color>& preyColors) const {
    ecosystem.getColors(predatorColors, preyColors);
}

void Simulation::getSize(std::vector<float>& predatorSizes, std::vector<float>& preySizes) const {
    ecosystem.getSize(predatorSizes, preySizes);
}

void Simulation::save() {
    const std::string path = logFilePath();
    logger.save(path);
    std::cout << "Data saved to " << path << std::endl;
}