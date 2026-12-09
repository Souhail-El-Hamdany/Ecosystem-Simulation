#pragma once

// Central tuning parameters for the ecosystem simulation.
// Rates marked "per second" are probabilities per simulated second
// (multiplied by deltaTime in update logic).
// Distances are in pixels, energies in abstract units.

namespace EcosystemConfig {

	// ---- Initial population (used by Simulation::startSim) ----
	inline constexpr int PREY_COUNT = 150;
	inline constexpr int PREDATOR_COUNT = 40;
	inline constexpr int PLANT_COUNT = 200;

	// ---- Vegetation ----
	inline constexpr float PLANT_INIT_ENERGY = 25.0f;
	inline constexpr float PLANT_MAX_ENERGY = 40.0f;
	inline constexpr float PLANT_REGEN_RATE = 4.0f;          // energy/sec
	inline constexpr float PLANT_REPRO_RATE = 1.0f;           // per second, while above threshold
	inline constexpr float PLANT_REPRO_THRESHOLD = 30.0f;
	inline constexpr float PLANT_MAX_COUNT = 400;             // carrying capacity
	inline constexpr float PLANT_SPAWN_RADIUS = 20.0f;        // max offset from parent
	inline constexpr float PLANT_CHILD_ENERGY = 15.0f;        // energy newborn plants start with

	// ---- Prey ----
	inline constexpr float PREY_INIT_ENERGY = 30.0f;
	inline constexpr float PREY_MAX_ENERGY = 100.0f;
	inline constexpr float PREY_SPEED = 2.2f;
	inline constexpr float PREY_METABOLISM = 0.8f;            // energy/sec
	inline constexpr float PREY_REPRO_RATE = 0.8f;            // per second, while above threshold
	inline constexpr float PREY_REPRO_THRESHOLD = 50.0f;
	inline constexpr float PREY_FEEDING_RATE = 1.0f;
	inline constexpr float PREY_DETECTION_RANGE = 90.0f;

	// ---- Predator ----
	inline constexpr float PREDATOR_INIT_ENERGY = 80.0f;
	inline constexpr float PREDATOR_MAX_ENERGY = 250.0f;
	inline constexpr float PREDATOR_SPEED = 3.4f;
	inline constexpr float PREDATOR_METABOLISM = 2.0f;        // energy/sec
	inline constexpr float PREDATOR_REPRO_RATE = 0.35f;       // per second, while above threshold
	inline constexpr float PREDATOR_DETECTION_RANGE = 130.0f;
	inline constexpr float PREDATOR_HUNTING_SUCCESS = 0.7f;   // chance a catch succeeds
	inline constexpr float PREDATOR_REPRO_THRESHOLD = 120.0f;
	inline constexpr float PREDATOR_FEEDING_RATE = 0.8f;

	// ---- Shared ----
	inline constexpr float MAX_AGE = 120.0f;                  // currently unused (see notes)
	inline constexpr float OFFSPRING_ENERGY_FRACTION = 0.5f;  // child starts with this fraction of repro threshold
}
