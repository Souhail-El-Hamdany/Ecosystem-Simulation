#include <SFML/Graphics.hpp>
#include <iostream>
#include "Simulation.h"
#include "Renderer.h"

int main() {
    sf::RenderWindow window(sf::VideoMode({ 400, 400 }), "Ecosystem Simulation");
    Simulation sim(1.0f, sf::Clock());
    Renderer renderer(window, sim);
    
    sim.startSim();
    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {
                if (keyEvent->code == sf::Keyboard::Key::Space) {
                    sim.togglePause(); // Toggle the paused state of the simulation
                }
                if (keyEvent->code == sf::Keyboard::Key::Up) {
                    sim.setTimeScale(sim.getTimeScale() + 0.5f); // Increase the time scale
                }
                if (keyEvent->code == sf::Keyboard::Key::Down) {
                    sim.setTimeScale(sim.getTimeScale() - 0.5f); // Decrease the time scale
                }
                if (keyEvent->code == sf::Keyboard::Key::Escape) {
                    window.close(); // Close the window
                }
                if (keyEvent->code == sf::Keyboard::Key::R) {
                    sim.startSim(); // Restart the simulation
                }
            }
        }

        sim.update();
        renderer.render();
    }

    sim.save();
    return 0;
}
