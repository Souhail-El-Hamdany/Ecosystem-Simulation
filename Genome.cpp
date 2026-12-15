#include "Genome.h"
#include "EcosystemConfig.h"

#include <algorithm>
#include <cmath>

std::uint8_t jitterChannel(std::uint8_t value, std::mt19937& gen, float sigma) {
    std::normal_distribution<float> noise(0.0f, sigma);
    const float jittered = std::clamp(static_cast<float>(value) + noise(gen), 0.0f, 255.0f);
    return static_cast<std::uint8_t>(std::lround(jittered));
}

// Gaussian perturbation scaled to the trait's value with probability GENOME_MUTATION_RATE
// and then clamped to [min, max]
float mutateTrait(float value, float min, float max, std::mt19937& gen) {
    std::bernoulli_distribution dist(EcosystemConfig::GENOME_MUTATION_RATE);
    if (dist(gen)) {
        const float sigma = EcosystemConfig::GENOME_MUTATION_SIGMA * std::max(std::fabs(value), 1.0f);
        std::normal_distribution<float> noise(0.0f, sigma);
        value+= noise(gen);
    }
    return std::clamp(value, min, max);
}

// Jitter for initial populations and migrants
float jitterTrait(float value, float min, float max, std::mt19937& gen) {
    const float sigma = EcosystemConfig::GENOME_MUTATION_SIGMA * std::max(std::fabs(value), 1.0f);
    std::normal_distribution<float> noise(0.0f, sigma);
    value += noise(gen);
    return std::clamp(value, min, max);
}

// Pick which parent to inherit from for each trait
template <typename T>
T pickParent(const T& parent1, const T& parent2, std::mt19937& gen) {
    std::bernoulli_distribution half(0.5f);
    return half(gen) ? parent1 : parent2;
}

sf::Color jitterColor(const sf::Color& color, std::mt19937& gen, float sigma) {
    return sf::Color(
        jitterChannel(color.r, gen, sigma),
        jitterChannel(color.g, gen, sigma),
        jitterChannel(color.b, gen, sigma),
        color.a
    );
}

sf::Color mutateColor(sf::Color color, std::mt19937& gen) {
    std::bernoulli_distribution dist(EcosystemConfig::GENOME_MUTATION_RATE);
    if (dist(gen)) {
        return jitterColor(color, gen, EcosystemConfig::GENOME_MUTATION_SIGMA * 255.0f);
    }
    return color;
}

// Jitter for age trait for initial populations and migrants
int jitterAge(float age, std::mt19937& gen) {
    return static_cast<int>(std::lround(jitterTrait(age, 1.0f, static_cast<float>(EcosystemConfig::MAX_AGE), gen)));
}

int mutateMaxAge(int maxAge, std::mt19937& gen) {
    return static_cast<int>(std::lround(mutateTrait(static_cast<float>(maxAge), 1.0f, static_cast<float>(EcosystemConfig::MAX_AGE), gen)));
}

Genome Genome::mutate(std::mt19937& gen) const {
    namespace cfg = EcosystemConfig;
    Genome child = *this;
    child.speed = mutateTrait(speed, cfg::GENOME_MIN_SPEED, cfg::GENOME_MAX_SPEED, gen);
    child.acceleration = mutateTrait(acceleration, cfg::GENOME_MIN_ACCELERATION, cfg::GENOME_MAX_ACCELERATION, gen);
    child.metabolismRate = mutateTrait(metabolismRate, 0.1f, cfg::GENOME_MAX_METABOLISM, gen);
    child.detectionRange = mutateTrait(detectionRange, cfg::GENOME_MIN_DETECTION_RANGE, cfg::GENOME_MAX_DETECTION_RANGE, gen);
    child.maxEnergy = mutateTrait(maxEnergy, cfg::GENOME_MIN_MAX_ENERGY, cfg::GENOME_MAX_MAX_ENERGY, gen);
    child.reproductionRate = mutateTrait(reproductionRate, cfg::GENOME_MIN_REPRODUCTION_RATE, cfg::GENOME_MAX_REPRODUCTION_RATE, gen);
    child.reproductionThreshold = mutateTrait(reproductionThreshold, 1.0f, child.maxEnergy, gen);
    child.feedingRate = mutateTrait(feedingRate, cfg::GENOME_MIN_FEEDING_RATE, cfg::GENOME_MAX_FEEDING_RATE, gen);
    child.huntingSuccessRate = mutateTrait(huntingSuccessRate, cfg::GENOME_MIN_HUNTING_SUCCESS_RATE, cfg::GENOME_MAX_HUNTING_SUCCESS_RATE, gen);
    child.size = mutateTrait(size, cfg::GENOME_MIN_SIZE, cfg::GENOME_MAX_SIZE, gen);
    child.threatRange = mutateTrait(threatRange, cfg::GENOME_MIN_THREAT_RANGE, cfg::GENOME_MAX_THREAT_RANGE, gen);

    child.maxAge = mutateMaxAge(maxAge, gen);
    child.adultAge = mutateTrait(adultAge, 1.0f, static_cast<float>(child.maxAge), gen);
    child.color = mutateColor(color, gen);
    child.generation = generation +1;
    return child;
}

Genome Genome::inherit(const Genome& parent1, const Genome& parent2, std::mt19937& gen) {
    Genome child;
    child.speed = pickParent(parent1.speed, parent2.speed, gen);
    child.acceleration = pickParent(parent1.acceleration, parent2.acceleration, gen);
    child.maxAge = pickParent(parent1.maxAge, parent2.maxAge, gen);
    child.adultAge = pickParent(parent1.adultAge, parent2.adultAge, gen);
    child.metabolismRate = pickParent(parent1.metabolismRate, parent2.metabolismRate, gen);
    child.detectionRange = pickParent(parent1.detectionRange, parent2.detectionRange, gen);
    child.threatRange = pickParent(parent1.threatRange, parent2.threatRange, gen);
    child.maxEnergy = pickParent(parent1.maxEnergy, parent2.maxEnergy, gen);
    child.reproductionRate = pickParent(parent1.reproductionRate, parent2.reproductionRate, gen);
    child.reproductionThreshold = pickParent(parent1.reproductionThreshold, parent2.reproductionThreshold, gen);
    child.feedingRate = pickParent(parent1.feedingRate, parent2.feedingRate, gen);
    child.huntingSuccessRate = pickParent(parent1.huntingSuccessRate, parent2.huntingSuccessRate, gen);
    child.size = pickParent(parent1.size, parent2.size, gen);
    child.color = pickParent(parent1.color, parent2.color, gen);
    child.generation = std::max(parent1.generation, parent2.generation);
    return child;
}

Genome Genome::createRandomPrey(std::mt19937& gen) {
    namespace cfg = EcosystemConfig;
    Genome prey;
    prey.speed = jitterTrait(cfg::PREY_SPEED, cfg::GENOME_MIN_SPEED, cfg::GENOME_MAX_SPEED, gen);
    prey.acceleration = jitterTrait(cfg::PREY_ACCELERATION, cfg::GENOME_MIN_ACCELERATION, cfg::GENOME_MAX_ACCELERATION, gen);
    prey.maxAge = jitterAge(cfg::MAX_AGE, gen);
    prey.adultAge = jitterTrait(cfg::ORGANISM_ADULT_AGE, 1.0f, cfg::MAX_AGE, gen);
    prey.metabolismRate = jitterTrait(cfg::PREY_METABOLISM, cfg::GENOME_MIN_METABOLISM, cfg::GENOME_MAX_METABOLISM, gen);
    prey.detectionRange = jitterTrait(cfg::PREY_DETECTION_RANGE, cfg::GENOME_MIN_DETECTION_RANGE, cfg::GENOME_MAX_DETECTION_RANGE, gen);
    prey.threatRange = jitterTrait(cfg::PREY_THREAT_RANGE, cfg::GENOME_MIN_THREAT_RANGE, cfg::GENOME_MAX_THREAT_RANGE, gen);
    prey.maxEnergy = jitterTrait(cfg::PREY_MAX_ENERGY, cfg::GENOME_MIN_MAX_ENERGY, cfg::GENOME_MAX_MAX_ENERGY, gen);
    prey.reproductionRate = jitterTrait(cfg::PREY_REPRO_RATE, cfg::GENOME_MIN_REPRODUCTION_RATE, cfg::GENOME_MAX_REPRODUCTION_RATE, gen);
    prey.reproductionThreshold = jitterTrait(cfg::PREY_REPRO_THRESHOLD, 0.0f, prey.maxEnergy, gen);
    prey.feedingRate = jitterTrait(cfg::PREY_FEEDING_RATE, cfg::GENOME_MIN_FEEDING_RATE, cfg::GENOME_MAX_FEEDING_RATE, gen);
    prey.huntingSuccessRate = 0.0f;
    prey.size = jitterTrait(cfg::PREY_SIZE, cfg::GENOME_MIN_SIZE, cfg::GENOME_MAX_SIZE, gen);
    prey.color = jitterColor(sf::Color(90, 200, 110), gen, cfg::GENOME_SPAWN_JITTER);
    prey.generation = 0;
    return prey;
}

Genome Genome::createRandomPredator(std::mt19937& gen) {
    namespace cfg = EcosystemConfig;
    Genome predator;
    predator.speed = jitterTrait(cfg::PREDATOR_SPEED, cfg::GENOME_MIN_SPEED, cfg::GENOME_MAX_SPEED, gen);
    predator.acceleration = jitterTrait(cfg::PREDATOR_ACCELERATION, cfg::GENOME_MIN_ACCELERATION, cfg::GENOME_MAX_ACCELERATION, gen);
    predator.maxAge = jitterAge(cfg::MAX_AGE, gen);
    predator.adultAge = jitterTrait(cfg::ORGANISM_ADULT_AGE, 1.0f, cfg::MAX_AGE, gen);
    predator.metabolismRate = jitterTrait(cfg::PREDATOR_METABOLISM, cfg::GENOME_MIN_METABOLISM, cfg::GENOME_MAX_METABOLISM, gen);
    predator.detectionRange = jitterTrait(cfg::PREDATOR_DETECTION_RANGE, cfg::GENOME_MIN_DETECTION_RANGE, cfg::GENOME_MAX_DETECTION_RANGE, gen);
    predator.threatRange = 0.0f; // predators don't flee; senseThreat is prey-only
    predator.maxEnergy = jitterTrait(cfg::PREDATOR_MAX_ENERGY, cfg::GENOME_MIN_MAX_ENERGY, cfg::GENOME_MAX_MAX_ENERGY, gen);
    predator.reproductionRate = jitterTrait(cfg::PREDATOR_REPRO_RATE, cfg::GENOME_MIN_REPRODUCTION_RATE, cfg::GENOME_MAX_REPRODUCTION_RATE, gen);
    predator.reproductionThreshold = jitterTrait(cfg::PREDATOR_REPRO_THRESHOLD, 0.0f, predator.maxEnergy, gen);
    predator.feedingRate = jitterTrait(cfg::PREDATOR_FEEDING_RATE, cfg::GENOME_MIN_FEEDING_RATE, cfg::GENOME_MAX_FEEDING_RATE, gen);
    predator.huntingSuccessRate = jitterTrait(cfg::PREDATOR_HUNTING_SUCCESS, cfg::GENOME_MIN_HUNTING_SUCCESS_RATE, cfg::GENOME_MAX_HUNTING_SUCCESS_RATE, gen);
    predator.size = jitterTrait(cfg::PREDATOR_SIZE, cfg::GENOME_MIN_SIZE, cfg::GENOME_MAX_SIZE, gen);
    predator.color = jitterColor(sf::Color(220, 60, 60), gen, cfg::GENOME_SPAWN_JITTER);
    predator.generation = 0;
    return predator;
}