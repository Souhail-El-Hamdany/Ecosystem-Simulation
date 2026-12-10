#include "DataLogger.h"

void DataLogger::open(const std::string& filename) {
    file.close();
    file.open(filename, std::ios::out | std::ios::trunc);
    if (file.is_open()) {
        file << "time,preys,predators,plants,avg_prey_energy,avg_pred_energy\n";
        file.flush();
    }
}

void DataLogger::logSnapshot(const SimSnapshot& snapshot) {
    snapshots.push_back(snapshot);
    if (file.is_open()) {
        file << snapshot.simTime << ','
             << snapshot.preyCount << ','
             << snapshot.predatorCount << ','
             << snapshot.vegetationCount << ','
             << snapshot.avgPreyEnergy << ','
             << snapshot.avgPredatorEnergy << "\n";
        file.flush();
    }
}

void DataLogger::save(const std::string& filename) {
    if (file.is_open()) {
        file.flush();
        file.close();
        return;
    }
    // Fallback: write everything collected so far (e.g. open() was never called)
    std::ofstream out(filename, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        return;
    }
    out << "time,preys,predators,plants,avg_prey_energy,avg_pred_energy\n";
    for (const auto& snapshot : snapshots) {
        out << snapshot.simTime << ','
            << snapshot.preyCount << ','
            << snapshot.predatorCount << ','
            << snapshot.vegetationCount << ','
            << snapshot.avgPreyEnergy << ','
            << snapshot.avgPredatorEnergy << "\n";
    }
    out.close();
}
