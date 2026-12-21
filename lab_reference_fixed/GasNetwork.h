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

struct ShortestPathResult {
    bool found = false;
    double lengthKm = 0;
    std::vector<int> stationIds;
    std::vector<int> pipeIds;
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
    ShortestPathResult shortestPath(int sourceId, int targetId,
        const std::unordered_map<int, Pipe>& pipes,
        const std::unordered_map<int, CompressorStation>& stations) const;
    long long maximumFlow(int sourceId, int targetId,
        const std::unordered_map<int, Pipe>& pipes,
        const std::unordered_map<int, CompressorStation>& stations) const;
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
void showShortestPath(const GasNetwork& network,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations);
void showMaximumFlow(const GasNetwork& network,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations);
