#pragma once

#include "Genome.h"
#include "EcosystemStats.h"

struct SimSnapshot {
    float simTime = 0.0f;
    
    int preyCount = 0;
    int predatorCount = 0;
    int vegetationCount = 0;

    float avgPreyEnergy = 0.0f;
    float avgPredatorEnergy = 0.0f;

    Genome avgPreyGenome{};
    Genome avgPredatorGenome{};

    GenomeTraitStats stddevPrey{};
    GenomeTraitStats stddevPredator{};
};
