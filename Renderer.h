#pragma once

#include <SFML/Graphics.hpp>
#include "Simulation.h"

class Renderer {
private:
    sf::RenderWindow& window;
    const Simulation& simulation;

    // Persistent render resources: the font/text and the vertex arrays are
    // created once and refilled each frame, and the position buffers are
    // reused so no per-frame heap allocations occur.
    sf::Font font;
    sf::Text text;
    bool fontLoaded = false;
    std::vector<sf::Vector2f> predatorPositions;
    std::vector<sf::Vector2f> preyPositions;
    std::vector<sf::Vector2f> plantPositions;
    std::vector<sf::Color> predatorColors;
    std::vector<sf::Color> preyColors;
    std::vector<float> predatorRadii;
    std::vector<float> preyRadii;
    sf::VertexArray predators;
    sf::VertexArray prey;
    sf::VertexArray plants;

public:
    Renderer(sf::RenderWindow& window, const Simulation& simulation);
    void render();
    void updateStats();
    float FPS();
};
