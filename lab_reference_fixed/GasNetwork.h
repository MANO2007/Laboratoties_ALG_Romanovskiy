#pragma once
#include "Pipe.h"
#include "CompressorStation.h"
#include <fstream>
#include <unordered_map>
#include <vector>

struct Connection {
    int pipeId;
    int inputStationId;
    int outputStationId;
};

class GasNetwork {
    std::unordered_map<int, Connection> connections;
public:
    bool isPipeUsed(int pipeId) const;
    bool connect(int pipeId, int inputStationId, int outputStationId,
        const std::unordered_map<int, Pipe>& pipes,
        const std::unordered_map<int, CompressorStation>& stations);
    void disconnectPipe(int pipeId);
    void disconnectStation(int stationId);
    void clear();
    void print() const;
    bool topologicalSort(const std::unordered_map<int, CompressorStation>& stations,
        std::vector<int>& order) const;
    void saveToFile(std::ofstream& file) const;
    bool loadFromFile(std::ifstream& file,
        const std::unordered_map<int, Pipe>& pipes,
        const std::unordered_map<int, CompressorStation>& stations);
};

void connectStations(GasNetwork& network,
    std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations);
void showTopologicalOrder(const GasNetwork& network,
    const std::unordered_map<int, CompressorStation>& stations);
