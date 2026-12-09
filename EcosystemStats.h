#pragma once


struct EcosystemStats {
	int preyCount = 0;
	int predatorCount = 0;
	int vegetationCount = 0;

	int births = 0;
	int deaths = 0;

	float avgPreyEnergy = 0.0f;
	float avgPredatorEnergy = 0.0f;
};
