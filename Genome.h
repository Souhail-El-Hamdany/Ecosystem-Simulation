#pragma once 

#include <SFML/Graphics.hpp>
#include <random>

struct Genome {

    // Physical attributes
    float speed;
    float acceleration;
    int maxAge;
    float adultAge;
    float metabolismRate;
    float detectionRange;
    float threatRange; // prey-only: predator detection range (0 for predators)
    float maxEnergy;
    float reproductionRate;
    float reproductionThreshold;
    float feedingRate;
    float huntingSuccessRate; // for predators

    // Appearance
    sf::Color color;
    float size;

    int generation;

    // returns a copy of the genome with mutated values
    Genome mutate(std::mt19937& gen) const;

    // returns a copy of the genome with values inherited from both parents (same concept as the crossover implemented in GA)
    static Genome inherit(const Genome& parent1, const Genome& parent2, std::mt19937& gen);

    static Genome createRandomPrey(std::mt19937& gen);
    static Genome createRandomPredator(std::mt19937& gen);
};
