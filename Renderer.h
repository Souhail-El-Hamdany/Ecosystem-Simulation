#pragma once

#include <SFML/Graphics.hpp>
#include "Simulation.h"

class Renderer {
private:
    sf::RenderWindow& window;
    const Simulation& simulation;

public:
    Renderer(sf::RenderWindow& window, const Simulation& simulation);
    void render();
    void updateStats();
    float FPS();
};
