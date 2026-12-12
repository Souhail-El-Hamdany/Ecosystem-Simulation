#pragma once

#include "Ecosystem.h"
#include "SimSnapshot.h"
#include "DataLogger.h"
#include <SFML/System/Time.hpp>
#include <string>

class Simulation {
private:
    Ecosystem ecosystem;
    DataLogger logger;

    sf::Clock clock;

    bool isRunning = true;
    float accumulator = 0.0f;
    const float fixedTimestep = 1.0f / 60.0f; // 60 FPS
    const float maxAccumulator = 0.25f; // Cap to avoid spiral of death after hitches
    float simTime = 0.0f;
    float lastLogTime = 0.0f;
    float timeScale;

public:
    void save();
    Simulation(float timeScale, sf::Clock clock);

    void startSim();
    void startSim(unsigned int seed, const std::string& csvPath);
    void update();
    // Advances the simulation by exactly one fixed timestep. Used by update()
    // and by headless runs that bypass the real-time accumulator.
    void stepFixed();
    float getSimTime() const { return simTime; }
    void setTimeScale(float scale);
    float getTimeScale() const { return timeScale; }
    void togglePause();
    bool isPaused() const { return !isRunning; }
    EcosystemStats getStats() const;
    void getPositions(std::vector<sf::Vector2f>& predatorPositions, std::vector<sf::Vector2f>& preyPositions) const;
    void getPlantPositions(std::vector<sf::Vector2f>& positions) const;
    void getColors(std::vector<sf::Color>& predatorColors, std::vector<sf::Color>& preyColors) const;
    void getSize(std::vector<float>& predatorSizes, std::vector<float>& preySizes) const;

    Ecosystem& getEcosystem() { return ecosystem; }
};
