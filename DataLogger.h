#pragma once

#include "SimSnapshot.h"
#include <vector>
#include <string>
#include <fstream>

struct DataLogger {
private:
    std::vector<SimSnapshot> snapshots;
    std::ofstream file;

public:
    void open(const std::string& filename);
    void logSnapshot(const SimSnapshot& snapshot);
    void save(const std::string& filename);
};
