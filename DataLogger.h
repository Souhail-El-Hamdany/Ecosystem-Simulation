#pragma once

#include "SimSnapshot.h"
#include <vector>
#include <string>
#include <fstream>

struct DataLogger {
private:
    // Fallback buffer, only populated while no output file is open
    // (i.e. open() was never called). When streaming to `file`, rows are
    // written immediately and nothing is retained.
    std::vector<SimSnapshot> snapshots;
    std::ofstream file;

    static const char* header();
    static void writeRow(std::ostream& out, const SimSnapshot& snapshot);

public:
    void open(const std::string& filename);
    void logSnapshot(const SimSnapshot& snapshot);
    void save(const std::string& filename);
};
