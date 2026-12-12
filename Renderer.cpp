#include "Renderer.h"
#include "Simulation.h"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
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
}

Renderer::Renderer(sf::RenderWindow& window, const Simulation& simulation)
    : window(window), simulation(simulation), text(font) {
    fontLoaded = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    text.setCharacterSize(16);
    text.setFillColor(sf::Color::White);
    text.setPosition({ 10.f, 10.f });

    predators.setPrimitiveType(sf::PrimitiveType::Triangles);
    prey.setPrimitiveType(sf::PrimitiveType::Triangles);
    plants.setPrimitiveType(sf::PrimitiveType::Triangles);
}

void Renderer::render() {
    window.clear();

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
