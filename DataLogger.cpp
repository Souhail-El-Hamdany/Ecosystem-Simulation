#include "DataLogger.h"

void DataLogger::open(const std::string& filename) {
    file.close();
    file.open(filename, std::ios::out | std::ios::trunc);
    if (file.is_open()) {
        file << "time,preys,predators,plants,avg_prey_energy,avg_pred_energy,prey_speed,prey_metabolism,prey_detection,prey_repro_thres,prey_max_age,prey_adult_age,prey_max_energy,prey_feeding,prey_repro_rate,prey_size,prey_gen,pred_speed,pred_metabolism,pred_detection,pred_repro_thres,pred_max_age,pred_adult_age,pred_max_energy,pred_feeding,pred_repro_rate,pred_size,pred_gen,pred_hunt_rate,prey_speed_sd,prey_metabolism_sd,prey_detection_sd,prey_repro_thres_sd,prey_max_age_sd,prey_adult_age_sd,prey_max_energy_sd,prey_feeding_sd,prey_repro_rate_sd,prey_size_sd,prey_gen_sd,pred_speed_sd,pred_metabolism_sd,pred_detection_sd,pred_repro_thres_sd,pred_max_age_sd,pred_adult_age_sd,pred_max_energy_sd,pred_feeding_sd,pred_repro_rate_sd,pred_size_sd,pred_gen_sd,pred_hunt_rate_sd\n";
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
             << snapshot.avgPredatorEnergy << ","
             << snapshot.avgPreyGenome.speed << ','
             << snapshot.avgPreyGenome.metabolismRate << ','
             << snapshot.avgPreyGenome.detectionRange << ','
             << snapshot.avgPreyGenome.reproductionThreshold << ','
             << snapshot.avgPreyGenome.maxAge << ','
             << snapshot.avgPreyGenome.adultAge << ','
             << snapshot.avgPreyGenome.maxEnergy << ","
             << snapshot.avgPreyGenome.feedingRate << ','
             << snapshot.avgPreyGenome.reproductionRate << ","
             << snapshot.avgPreyGenome.size << ","
             << snapshot.avgPreyGenome.generation << ','
             << snapshot.avgPredatorGenome.speed << ','
             << snapshot.avgPredatorGenome.metabolismRate << ','
             << snapshot.avgPredatorGenome.detectionRange << ','
             << snapshot.avgPredatorGenome.reproductionThreshold << ','
             << snapshot.avgPredatorGenome.maxAge << ','
             << snapshot.avgPredatorGenome.adultAge << ','
             << snapshot.avgPredatorGenome.maxEnergy << ','
             << snapshot.avgPredatorGenome.feedingRate << ','
             << snapshot.avgPredatorGenome.reproductionRate << ','
             << snapshot.avgPredatorGenome.size << ','
             << snapshot.avgPredatorGenome.generation << ','
             << snapshot.avgPredatorGenome.huntingSuccessRate << ','
             << snapshot.stddevPrey.speed << ','
             << snapshot.stddevPrey.metabolismRate << ','
             << snapshot.stddevPrey.detectionRange << ','
             << snapshot.stddevPrey.reproductionThreshold << ','
             << snapshot.stddevPrey.maxAge << ','
             << snapshot.stddevPrey.adultAge << ','
             << snapshot.stddevPrey.maxEnergy << ','
             << snapshot.stddevPrey.feedingRate << ','
             << snapshot.stddevPrey.reproductionRate << ','
             << snapshot.stddevPrey.size << ','
             << snapshot.stddevPrey.generation << ','
             << snapshot.stddevPredator.speed << ','
             << snapshot.stddevPredator.metabolismRate << ','
             << snapshot.stddevPredator.detectionRange << ','
             << snapshot.stddevPredator.reproductionThreshold << ','
             << snapshot.stddevPredator.maxAge << ','
             << snapshot.stddevPredator.adultAge << ','
             << snapshot.stddevPredator.maxEnergy << ','
             << snapshot.stddevPredator.feedingRate << ','
             << snapshot.stddevPredator.reproductionRate << ','
             << snapshot.stddevPredator.size << ','
             << snapshot.stddevPredator.generation << ','
             << snapshot.stddevPredator.huntingSuccessRate << '\n';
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
    out << "time,preys,predators,plants,avg_prey_energy,avg_pred_energy,avg_prey_speed,avg_prey_metabolism,avg_prey_detection,avg_prey_repro_thresh,avg_prey_max_age,avg_prey_max_energy,avg_prey_feeding,avg_prey_repro_rate,avg_prey_size,avg_prey_generation,avg_pred_speed,avg_pred_metabolism,avg_pred_detection,avg_pred_repro_thresh,avg_pred_max_age,avg_pred_max_energy,avg_pred_feeding,avg_pred_repro_rate,avg_pred_size,avg_pred_generation,avg_pred_hunting_success\n";
    for (const auto& snapshot : snapshots) {
        out << snapshot.simTime << ','
            << snapshot.preyCount << ','
            << snapshot.predatorCount << ','
            << snapshot.vegetationCount << ','
            << snapshot.avgPreyEnergy << ','
            << snapshot.avgPredatorEnergy << '\n';
    }
    out.close();
}
