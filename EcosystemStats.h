#pragma once

#include "Genome.h"

// Per-trait spread (population standard deviation) of a group of genomes.
// All fields are floats so fractional deviations of integer traits
// (maxAge, generation) are preserved.
struct GenomeTraitStats {
	float speed = 0.0f;
	float acceleration = 0.0f;
	float maxAge = 0.0f;
	float adultAge = 0.0f;
	float metabolismRate = 0.0f;
	float detectionRange = 0.0f;
	float threatRange = 0.0f;
	float maxEnergy = 0.0f;
	float reproductionRate = 0.0f;
	float reproductionThreshold = 0.0f;
	float feedingRate = 0.0f;
	float huntingSuccessRate = 0.0f;
	float size = 0.0f;
	float generation = 0.0f;
};

struct EcosystemStats {
	int preyCount = 0;
	int predatorCount = 0;
	int vegetationCount = 0;

	int births = 0;
	int deaths = 0;

	float avgPreyEnergy = 0.0f;
	float avgPredatorEnergy = 0.0f;
	
	Genome avgPreyGenome{};
	Genome avgPredatorGenome{};

	GenomeTraitStats stddevPrey{};
	GenomeTraitStats stddevPredator{};

};
