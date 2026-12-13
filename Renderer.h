#pragma once

#include <SFML/Graphics.hpp>
#include "Simulation.h"
#include "TerrainField.h"

class Renderer {
private:
    sf::RenderWindow& window;
    Simulation& simulation;
    const TerrainField& terrainField;

    // Persistent render resources: the font/text and the vertex arrays are
    // created once and refilled each frame, and the position buffers are
    // reused so no per-frame heap allocations occur. terrainMesh is built
    // once because the terrain never changes.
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
    sf::VertexArray terrainMesh;

public:
    Renderer(sf::RenderWindow& window, Simulation& simulation, const TerrainField& terrain);

    void render();
    void updateStats();
    float FPS();
};
