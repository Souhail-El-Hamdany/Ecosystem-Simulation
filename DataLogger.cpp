#include "DataLogger.h"

const char* DataLogger::header() {
    return "time,preys,predators,plants,avg_prey_energy,avg_pred_energy,prey_speed,prey_acceleration,prey_metabolism,prey_detection,prey_repro_thres,prey_max_age,prey_adult_age,prey_max_energy,prey_feeding,prey_threat_range,prey_repro_rate,prey_size,prey_gen,pred_speed,pred_acceleration,pred_metabolism,pred_detection,pred_repro_thres,pred_max_age,pred_adult_age,pred_max_energy,pred_feeding,pred_repro_rate,pred_size,pred_gen,pred_hunt_rate,prey_speed_sd,prey_acceleration_sd,prey_metabolism_sd,prey_detection_sd,prey_repro_thres_sd,prey_max_age_sd,prey_adult_age_sd,prey_max_energy_sd,prey_feeding_sd,prey_threat_range_sd,prey_repro_rate_sd,prey_size_sd,prey_gen_sd,pred_speed_sd,pred_acceleration_sd,pred_metabolism_sd,pred_detection_sd,pred_repro_thres_sd,pred_max_age_sd,pred_adult_age_sd,pred_max_energy_sd,pred_feeding_sd,pred_repro_rate_sd,pred_size_sd,pred_gen_sd,pred_hunt_rate_sd\n";
}

void DataLogger::writeRow(std::ostream& out, const SimSnapshot& snapshot) {
    out << snapshot.simTime << ','
        << snapshot.preyCount << ','
        << snapshot.predatorCount << ','
        << snapshot.vegetationCount << ','
        << snapshot.avgPreyEnergy << ','
        << snapshot.avgPredatorEnergy << ','
        << snapshot.avgPreyGenome.speed << ','
        << snapshot.avgPreyGenome.acceleration << ','
        << snapshot.avgPreyGenome.metabolismRate << ','
        << snapshot.avgPreyGenome.detectionRange << ','
        << snapshot.avgPreyGenome.reproductionThreshold << ','
        << snapshot.avgPreyGenome.maxAge << ','
        << snapshot.avgPreyGenome.adultAge << ','
        << snapshot.avgPreyGenome.maxEnergy << ','
        << snapshot.avgPreyGenome.feedingRate << ','
        << snapshot.avgPreyGenome.threatRange << ','
        << snapshot.avgPreyGenome.reproductionRate << ','
        << snapshot.avgPreyGenome.size << ','
        << snapshot.avgPreyGenome.generation << ','
        << snapshot.avgPredatorGenome.speed << ','
        << snapshot.avgPredatorGenome.acceleration << ','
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
        << snapshot.stddevPrey.acceleration << ','
        << snapshot.stddevPrey.metabolismRate << ','
        << snapshot.stddevPrey.detectionRange << ','
        << snapshot.stddevPrey.reproductionThreshold << ','
        << snapshot.stddevPrey.maxAge << ','
        << snapshot.stddevPrey.adultAge << ','
        << snapshot.stddevPrey.maxEnergy << ','
        << snapshot.stddevPrey.feedingRate << ','
        << snapshot.stddevPrey.threatRange << ','
        << snapshot.stddevPrey.reproductionRate << ','
        << snapshot.stddevPrey.size << ','
        << snapshot.stddevPrey.generation << ','
        << snapshot.stddevPredator.speed << ','
        << snapshot.stddevPredator.acceleration << ','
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
}

void DataLogger::open(const std::string& filename) {
    file.close();
    file.open(filename, std::ios::out | std::ios::trunc);
    if (file.is_open()) {
        file << header();
        file.flush();
    }
}

void DataLogger::logSnapshot(const SimSnapshot& snapshot) {
    if (file.is_open()) {
        writeRow(file, snapshot);
        file.flush();
    }
    else {
        // No output file: retain snapshots so save() can write them later.
        snapshots.push_back(snapshot);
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
    out << header();
    for (const auto& snapshot : snapshots) {
        writeRow(out, snapshot);
    }
    out.close();
}
