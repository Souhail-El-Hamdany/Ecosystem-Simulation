#include "Renderer.h"
#include "Simulation.h"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>

Renderer::Renderer(sf::RenderWindow& window, const Simulation& simulation) : window(window), simulation(simulation) {}

void Renderer::render() {
    window.clear();
    
    // Render organisms
    auto positions = simulation.getPositions();
    for (const auto& position : positions.first) {
        sf::CircleShape predator(5.f);
        predator.setPosition(position);
        predator.setFillColor(sf::Color::Red);
        window.draw(predator);
    }
    
    for (const auto& position : positions.second) {
        sf::CircleShape prey(3.f);
        prey.setPosition(position);
        prey.setFillColor(sf::Color::Yellow);
        window.draw(prey);
    }
    
    // Render plants
    auto plantPositions = simulation.getPlantPositions();
    for (const auto& position : plantPositions) {
        sf::CircleShape plant(2.f);
        plant.setPosition(position);
        plant.setFillColor(sf::Color::Green);
        window.draw(plant);
    }
    updateStats();
    window.display();
}

void Renderer::updateStats() {
    sf::Font font("C:/Windows/Fonts/arial.ttf");
    sf::Text text(font);
    EcosystemStats stats = simulation.getStats();
    text.setString("Prey: " + std::to_string(stats.preyCount) + "\nPredators: " + std::to_string(stats.predatorCount) + "\nPlants: " + std::to_string(stats.vegetationCount) + "FPS: " + std::to_string(FPS()));
    text.setPosition({ 10.f, 10.f });
    text.setCharacterSize(16);
    text.setFillColor(sf::Color::White);
    window.draw(text);
}

float Renderer::FPS() {
    static sf::Clock clock;
    return 1.f / clock.restart().asSeconds();
}
