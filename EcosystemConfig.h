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
	inline constexpr float PLANT_MAX_COUNT = 2000;            // carrying capacity
	inline constexpr float PLANT_SPAWN_RADIUS = 25.0f;        // max offset from parent
	inline constexpr float PLANT_CHILD_ENERGY = 15.0f;        // energy newborn plants start with
	inline constexpr float PLANT_ADULT_AGE = 20.0f;			// age at which plants become adults (reproduction)
	inline constexpr int PLANT_REPRO_INTERVAL_TICKS = 6;           // how often plants reproduce (in update ticks)
	inline constexpr int PLANT_MAX_PER_CELL = 20;                  // max plants per terrain cell (soft local cap)
	
	// ---- Prey ----
	inline constexpr float PREY_INIT_ENERGY = 50.0f;
	inline constexpr float PREY_MAX_ENERGY = 150.0f;
	inline constexpr float PREY_SPEED = 2.3f;
	inline constexpr float PREY_ACCELERATION = 6.0f;       // px/s^2; ~0.4s to top speed
	inline constexpr float PREY_METABOLISM = 0.7f;            // energy/sec
	inline constexpr float PREY_REPRO_RATE = 0.4f;            // per second, while above threshold
	inline constexpr float PREY_REPRO_THRESHOLD = 70.0f;
	inline constexpr float PREY_FEEDING_RATE = 1.0f;
	inline constexpr float PREY_DETECTION_RANGE = 70.0f;
	inline constexpr float PREY_THREAT_RANGE = 120.0f;        // predator sense range for fleeing
	inline constexpr float PREY_CHILD_ENERGY = 15.0f;        // energy newborn prey start with
	inline constexpr float PREY_MAX_COUNT = 1500;             // carrying capacity
	inline constexpr float PREY_SPAWN_RADIUS = 20.0f;        // max offset from parent
	inline constexpr float PREY_SIZE = 3.0f;               // render radius / body size

	// ---- Predator ----
	inline constexpr float PREDATOR_INIT_ENERGY = 140.0f;
	inline constexpr float PREDATOR_MAX_ENERGY = 300.0f;
	inline constexpr float PREDATOR_SPEED = 4.5f;
	inline constexpr float PREDATOR_ACCELERATION = 11.0f;    // px/s^2; ~0.4s to top speed
	inline constexpr float PREDATOR_METABOLISM = 0.6f;        // energy/sec
	inline constexpr float PREDATOR_DETECTION_RANGE = 50.0f;
	inline constexpr float PREDATOR_HUNTING_SUCCESS = 0.3f;   // chance a catch succeeds
	inline constexpr float PREDATOR_REPRO_RATE = 0.08f;      // per second, while above threshold
	inline constexpr float PREDATOR_REPRO_THRESHOLD = 120.0f;
	inline constexpr float PREDATOR_FEEDING_RATE = 1.0f;
	inline constexpr float PREDATOR_SPAWN_RADIUS = 20.0f;        // max offset from parent
	inline constexpr float PREDATOR_CHILD_ENERGY = 40.0f;        // energy newborn predators start with
	inline constexpr float PREDATOR_MAX_COUNT = 300;            // carrying capacity
	inline constexpr float PREDATOR_SIZE = 5.0f;             // render radius / body size

	// ---- Spontaneous immigration (random seeds / migrants) ----
	// Per-second probability of one new organism appearing at a random
	// position, capped by each species' carrying capacity. Rescues
	// populations from absorbing extinction.
	inline constexpr float SPAWN_PLANT_RATE = 0.05f;         // expected plants/sec
	inline constexpr float SPAWN_PREY_RATE = 0.05f;          // expected prey/sec
	inline constexpr float SPAWN_PREDATOR_RATE = 0.02f;      // expected predators/sec
	

	// ---- Stamina / effort ----
	// Organisms burn stamina per second based on what they're doing
	// (Effort enum in Organism.h): fleeing/pursuit drains most, traveling
	// to food less, wandering least. At zero stamina the organism rests:
	// it stops moving and regenerates until RESUME_FRACTION of max.
	struct StaminaParams {
		float max;              // stamina capacity
		float drainWandering;   // per second while wandering
		float drainSearching;   // per second while moving to food/quarry-adjacent seek
		float drainFleeing;     // per second while fleeing (prey) or chasing (predator)
		float regen;            // per second while resting
		float resumeFraction;   // resume moving at this fraction of max
	};
	inline constexpr StaminaParams PREY_STAMINA{ 500.0f, 1.0f, 5.0f, 18.0f, 12.0f, 0.4f };
	inline constexpr StaminaParams PREDATOR_STAMINA{ 1000.0f, 2.0f, 8.0f, 25.0f, 10.0f, 0.4f };

	// ---- Spatial grid ----
	inline constexpr float GRID_CELL_SIZE = 100.0f;        // spatial hash cell edge length

	// ---- Shared ----
	inline constexpr unsigned int SIMULATION_SEED = 10u;   // RNG seed; chosen so populations coexist and oscillate
	inline constexpr int SENSE_INTERVAL_TICKS = 4;        // minimum ticks between target re-queries
	inline constexpr int SENSE_INTERVAL_MAX_TICKS = 8;   // maximum; each organism draws a period in [MIN, MAX]
	inline constexpr float MAX_AGE = 5000.0f;              // max organism age in simulation seconds
	inline constexpr float ORGANISM_ADULT_AGE = 20.0f;		// age at which organisms become adults (reproduction)

	// ---- Genome mutation / Inheritance ----
	inline constexpr float GENOME_MUTATION_RATE = 0.25f;    // probability of a gene mutating during reproduction
	inline constexpr float GENOME_MUTATION_SIGMA = 0.1f;    // standard deviation for Gaussian mutation
	inline constexpr float GENOME_SPAWN_JITTER = 0.5f;		// trait spread for random genomes
	
	inline constexpr float GENOME_MAX_SPEED = 15.0f;
	inline constexpr float GENOME_MIN_SPEED = 0.2f;

	inline constexpr float GENOME_MAX_ACCELERATION = 30.0f;
	inline constexpr float GENOME_MIN_ACCELERATION = 0.5f;

	inline constexpr float GENOME_MAX_MAX_ENERGY = 2000.0f;
	inline constexpr float GENOME_MIN_MAX_ENERGY = 5.0f;

	inline constexpr float GENOME_MAX_METABOLISM = 10.0f;
	inline constexpr float GENOME_MIN_METABOLISM = 0.01f;

	inline constexpr float GENOME_MAX_DETECTION_RANGE = 500.0f;
	inline constexpr float GENOME_MIN_DETECTION_RANGE = 5.0f;

	inline constexpr float GENOME_MAX_THREAT_RANGE = 500.0f;
	inline constexpr float GENOME_MIN_THREAT_RANGE = 5.0f;

	inline constexpr float GENOME_MAX_FEEDING_RATE = 5.0f;
	inline constexpr float GENOME_MIN_FEEDING_RATE = 0.1f;

	inline constexpr float GENOME_MAX_SIZE = 30.0f;
	inline constexpr float GENOME_MIN_SIZE = 1.0f;
	
	inline constexpr float GENOME_MAX_HUNTING_SUCCESS_RATE = 1.0f;
	inline constexpr float GENOME_MIN_HUNTING_SUCCESS_RATE = 0.0f;

	inline constexpr float GENOME_MAX_REPRODUCTION_RATE = 2.0f; // per second
	inline constexpr float GENOME_MIN_REPRODUCTION_RATE = 0.0f;

	// ---- TERRAIN ----
	inline constexpr int TERRAIN_CELL_SIZE = 40;
	inline constexpr float TERRAIN_WATER_FRACTION = 0.2f;
	inline constexpr float TERRAIN_FERTILE_FRACTION = 0.3f; // rendered as grass
	inline constexpr float TERRAIN_NORMAL_FRACTION = 0.4f;	// rendered as sand
	inline constexpr float TERRAIN_IMPASSABLE_FRACTION = 0.1f;	// rendered as rocky
	
	inline constexpr float TERRAIN_FERTILE_ENERGY_BONUS = 1.5f; // energy bonus for fertile terrain
	inline constexpr float TERRAIN_NORMAL_ENERGY_BONUS = 1.0f; // energy bonus for normal terrain
	inline constexpr float TERRAIN_WATER_ENERGY_BONUS = 0.5f; // energy bonus for water
	inline constexpr float TERRAIN_IMPASSABLE_ENERGY_BONUS = 0.0f; // energy bonus for impassable terrain

}
