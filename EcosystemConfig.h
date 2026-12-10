#pragma once
#include <string>

// Central tuning parameters for the ecosystem simulation.
// Rates marked "per second" are probabilities per simulated second
// (multiplied by deltaTime in update logic).
// Distances are in pixels, energies in abstract units.

namespace EcosystemConfig {
	inline const std::string DATA_LOG_FILE = "simulation_data.csv";

	// ---- Initial population (used by Simulation::startSim) ----
	inline constexpr int PREY_COUNT = 200;
	inline constexpr int PREDATOR_COUNT = 50;
	inline constexpr int PLANT_COUNT = 300;

	// ---- Vegetation ----
	inline constexpr float PLANT_INIT_ENERGY = 80.0f;
	inline constexpr float PLANT_MAX_ENERGY = 120.0f;
	inline constexpr float PLANT_REGEN_RATE = 10.0f;         // energy/sec
	inline constexpr float PLANT_REPRO_RATE = 0.35f;         // per second, while above threshold
	inline constexpr float PLANT_REPRO_THRESHOLD = 30.0f;
	inline constexpr float PLANT_MAX_COUNT = 800;             // carrying capacity
	inline constexpr float PLANT_SPAWN_RADIUS = 25.0f;        // max offset from parent
	inline constexpr float PLANT_CHILD_ENERGY = 15.0f;        // energy newborn plants start with

	// ---- Prey ----
	inline constexpr float PREY_INIT_ENERGY = 50.0f;
	inline constexpr float PREY_MAX_ENERGY = 150.0f;
	inline constexpr float PREY_SPEED = 2.3f;
	inline constexpr float PREY_METABOLISM = 0.7f;            // energy/sec
	inline constexpr float PREY_REPRO_RATE = 0.4f;            // per second, while above threshold
	inline constexpr float PREY_REPRO_THRESHOLD = 70.0f;
	inline constexpr float PREY_FEEDING_RATE = 1.0f;
	inline constexpr float PREY_DETECTION_RANGE = 70.0f;
	inline constexpr float PREY_CHILD_ENERGY = 15.0f;        // energy newborn prey start with
	inline constexpr float PREY_MAX_COUNT = 700;              // carrying capacity
	inline constexpr float PREY_SPAWN_RADIUS = 20.0f;        // max offset from parent
	inline constexpr float PREY_TO_PREDATOR_CONVERSION = 0.02f; // chance a prey birth becomes a predator

	// ---- Predator ----
	inline constexpr float PREDATOR_INIT_ENERGY = 140.0f;
	inline constexpr float PREDATOR_MAX_ENERGY = 300.0f;
	inline constexpr float PREDATOR_SPEED = 4.5f;
	inline constexpr float PREDATOR_METABOLISM = 0.6f;        // energy/sec
	inline constexpr float PREDATOR_DETECTION_RANGE = 50.0f;
	inline constexpr float PREDATOR_HUNTING_SUCCESS = 0.3f;   // chance a catch succeeds
	inline constexpr float PREDATOR_REPRO_RATE = 0.08f;      // per second, while above threshold
	inline constexpr float PREDATOR_REPRO_THRESHOLD = 120.0f;
	inline constexpr float PREDATOR_FEEDING_RATE = 1.0f;
	inline constexpr float PREDATOR_SPAWN_RADIUS = 20.0f;        // max offset from parent
	inline constexpr float PREDATOR_CHILD_ENERGY = 40.0f;        // energy newborn predators start with
	inline constexpr float PREDATOR_MAX_COUNT = 100;             // carrying capacity

	// ---- Spontaneous immigration (random seeds / migrants) ----
	// Per-second probability of one new organism appearing at a random
	// position, capped by each species' carrying capacity. Rescues
	// populations from absorbing extinction.
	inline constexpr float SPAWN_PLANT_RATE = 0.05f;         // expected plants/sec
	inline constexpr float SPAWN_PREY_RATE = 0.05f;          // expected prey/sec
	inline constexpr float SPAWN_PREDATOR_RATE = 0.02f;      // expected predators/sec

	// ---- Spatial grid ----
	inline constexpr float GRID_CELL_SIZE = 100.0f;        // spatial hash cell edge length

	// ---- Shared ----
	inline constexpr unsigned int SIMULATION_SEED = 10u;   // RNG seed; chosen so populations coexist and oscillate
	inline constexpr int SENSE_INTERVAL_TICKS = 4;        // ticks between target re-queries
	inline constexpr float MAX_AGE = 600.0f;                  // max organism age in simulation seconds
}
