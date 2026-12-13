#include "Renderer.h"
#include "Simulation.h"
#include "EcosystemConfig.h"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>

namespace {
constexpr int CIRCLE_SEGMENTS = 12;
constexpr float TWO_PI = 6.28318530717958647692f;

// Appends a triangle-fan circle (as individual triangles) to a VertexArray.
void appendCircle(sf::VertexArray& array, sf::Vector2f center, float radius, sf::Color color) {
    for (int i = 0; i < CIRCLE_SEGMENTS; ++i) {
        const float a0 = TWO_PI * static_cast<float>(i) / CIRCLE_SEGMENTS;
        const float a1 = TWO_PI * static_cast<float>(i + 1) / CIRCLE_SEGMENTS;
        sf::Vertex v[3];
        v[0].position = center;
        v[0].color = color;
        v[1].position = { center.x + radius * std::cos(a0), center.y + radius * std::sin(a0) };
        v[1].color = color;
        v[2].position = { center.x + radius * std::cos(a1), center.y + radius * std::sin(a1) };
        v[2].color = color;
        for (const auto& vertex : v) {
            array.append(vertex);
        }
    }
}

// Appends a quad as two triangles (6 vertices) to a Triangles VertexArray.
void appendQuad(sf::VertexArray& array, sf::Vector2f position, sf::Vector2f size, sf::Color color) {
    const sf::Vector2f p1 = position;
    const sf::Vector2f p2 = { position.x + size.x, position.y };
    const sf::Vector2f p3 = { position.x + size.x, position.y + size.y };
    const sf::Vector2f p4 = { position.x, position.y + size.y };
    for (const auto& v : { p1, p2, p3, p1, p3, p4 }) {
        array.append(sf::Vertex{ v, color });
    }
}
} // namespace

Renderer::Renderer(sf::RenderWindow& window, Simulation& simulation, const TerrainField& terrain)
    : window(window), simulation(simulation), terrainField(terrain), text(font) {
    fontLoaded = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    text.setCharacterSize(16);
    text.setFillColor(sf::Color::White);
    text.setPosition({ 10.f, 10.f });

    predators.setPrimitiveType(sf::PrimitiveType::Triangles);
    prey.setPrimitiveType(sf::PrimitiveType::Triangles);
    plants.setPrimitiveType(sf::PrimitiveType::Triangles);

    // Terrain is static: bake the whole map into one vertex array once.
    terrainMesh.setPrimitiveType(sf::PrimitiveType::Triangles);
    const auto& cells = terrainField.GetTerrainMap();
    const float cell = static_cast<float>(EcosystemConfig::TERRAIN_CELL_SIZE);
    for (size_t y = 0; y < cells.size(); ++y) {
        for (size_t x = 0; x < cells[y].size(); ++x) {
            appendQuad(terrainMesh,
                sf::Vector2f(static_cast<float>(x) * cell, static_cast<float>(y) * cell),
                sf::Vector2f(cell, cell),
                terrainField.GetTerrainColor(cells[y][x]));
        }
    }
}

void Renderer::render() {
    window.clear();
    window.draw(terrainMesh);
    
    // Reuse member buffers; clear() keeps their capacity.
    simulation.getPositions(predatorPositions, preyPositions);
    simulation.getColors(predatorColors, preyColors);
    simulation.getSize(predatorRadii, preyRadii);
    simulation.getPlantPositions(plantPositions);

    predators.clear();
    for (size_t i = 0; i < predatorPositions.size(); ++i) {
        appendCircle(predators, predatorPositions[i], predatorRadii[i], predatorColors[i]);
    }
    window.draw(predators);

    prey.clear();
    for (size_t i = 0; i < preyPositions.size(); ++i) {
        appendCircle(prey, preyPositions[i], preyRadii[i], preyColors[i]);
    }
    window.draw(prey);

    plants.clear();
    for (size_t i = 0; i < plantPositions.size(); ++i) {
        appendCircle(plants, plantPositions[i], 2.f, sf::Color::Yellow);
    }
    window.draw(plants);

    updateStats();
    window.display();
}

void Renderer::updateStats() {
    if (!fontLoaded) {
        return;
    }
    EcosystemStats stats = simulation.getStats();
    text.setString("Prey: " + std::to_string(stats.preyCount) + "\nPredators: " + std::to_string(stats.predatorCount) + "\nPlants: " + std::to_string(stats.vegetationCount) + "FPS: " + std::to_string(FPS()));
    window.draw(text);
}

float Renderer::FPS() {
    static sf::Clock clock;
    return 1.f / clock.restart().asSeconds();
}
