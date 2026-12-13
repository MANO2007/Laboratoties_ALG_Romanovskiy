#include "GasNetwork.h"
#include "Utils.h"
#include <algorithm>
#include <functional>
#include <iostream>
#include <queue>
#include <string>
#include <utility>

namespace {
bool allowedDiameter(double diameter) {
    return diameter == 500 || diameter == 700 || diameter == 1000 || diameter == 1400;
}
}

bool GasNetwork::isPipeUsed(int pipeId) const {
    return connections.find(pipeId) != connections.end();
}

bool GasNetwork::connect(int pipeId, int inputStationId, int outputStationId,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations) {
    if (pipes.count(pipeId) == 0 || isPipeUsed(pipeId) ||
        stations.find(inputStationId) == stations.end() ||
        stations.find(outputStationId) == stations.end() ||
        inputStationId == outputStationId ||
        !allowedDiameter(pipes.at(pipeId).getDiameter())) {
        return false;
    }
    connections.emplace(pipeId, Connection{pipeId, inputStationId, outputStationId});
    LOG("connect pipe=" + std::to_string(pipeId) + " input=" +
        std::to_string(inputStationId) + " output=" + std::to_string(outputStationId));
    return true;
}

void GasNetwork::disconnectPipe(int pipeId) {
    if (connections.erase(pipeId) != 0) {
        LOG("disconnect pipe=" + std::to_string(pipeId));
    }
}

void GasNetwork::disconnectStation(int stationId) {
    std::vector<int> pipeIds;
    for (const auto& pair : connections) {
        if (pair.second.inputStationId == stationId ||
            pair.second.outputStationId == stationId) {
            pipeIds.push_back(pair.first);
        }
    }
    for (int pipeId : pipeIds) {
        connections.erase(pipeId);
        LOG("disconnect pipe=" + std::to_string(pipeId) +
            " station=" + std::to_string(stationId));
    }
}

void GasNetwork::clear() {
    connections.clear();
}

void GasNetwork::print() const {
    if (connections.empty()) {
        std::cout << "Соединений в сети нет.\n";
        return;
    }
    std::vector<int> pipeIds;
    for (const auto& pair : connections) pipeIds.push_back(pair.first);
    std::sort(pipeIds.begin(), pipeIds.end());
    for (int pipeId : pipeIds) {
        const Connection& edge = connections.at(pipeId);
        std::cout << "КС " << edge.inputStationId << " → КС " << edge.outputStationId
            << " (труба " << edge.pipeId << ")\n";
    }
}

bool GasNetwork::topologicalSort(
    const std::unordered_map<int, CompressorStation>& stations,
    std::vector<int>& order) const {
    order.clear();
    std::unordered_map<int, int> indegree;
    std::unordered_map<int, std::vector<int>> outgoing;
    for (const auto& pair : stations) indegree.emplace(pair.first, 0);
    for (const auto& pair : connections) {
        const Connection& edge = pair.second;
        if (indegree.find(edge.inputStationId) == indegree.end() ||
            indegree.find(edge.outputStationId) == indegree.end()) return false;
        ++indegree.at(edge.outputStationId);
        outgoing[edge.inputStationId].push_back(edge.outputStationId);
    }

    std::priority_queue<int, std::vector<int>, std::greater<int>> ready;
    for (const auto& pair : indegree) {
        if (pair.second == 0) ready.push(pair.first);
    }
    while (!ready.empty()) {
        int stationId = ready.top();
        ready.pop();
        order.push_back(stationId);
        for (int next : outgoing[stationId]) {
            if (--indegree.at(next) == 0) ready.push(next);
        }
    }
    return order.size() == stations.size();
}

void GasNetwork::saveToFile(std::ofstream& file) const {
    file << connections.size() << '\n';
    std::vector<int> pipeIds;
    for (const auto& pair : connections) pipeIds.push_back(pair.first);
    std::sort(pipeIds.begin(), pipeIds.end());
    for (int pipeId : pipeIds) {
        const Connection& edge = connections.at(pipeId);
        file << edge.pipeId << ' ' << edge.inputStationId << ' '
            << edge.outputStationId << '\n';
    }
}

bool GasNetwork::loadFromFile(std::ifstream& file,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations) {
    file >> std::ws;
    if (file.bad()) return false;
    if (file.eof()) {
        file.clear(); // Старый формат без секции соединений.
        clear();
        return true;
    }

    int count = 0;
    if (!(file >> count) || count < 0 || static_cast<size_t>(count) > pipes.size()) return false;
    GasNetwork loaded;
    for (int i = 0; i < count; ++i) {
        int pipeId = 0, inputId = 0, outputId = 0;
        if (!(file >> pipeId >> inputId >> outputId) ||
            !loaded.connect(pipeId, inputId, outputId, pipes, stations)) return false;
    }
    file >> std::ws;
    if (!file.eof() || file.bad()) return false;
    file.clear();
    connections = std::move(loaded.connections);
    return true;
}

void connectStations(GasNetwork& network,
    std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations) {
    int inputId = readInt("ID КС входа: ");
    int outputId = readInt("ID КС выхода: ");
    if (stations.find(inputId) == stations.end() ||
        stations.find(outputId) == stations.end() || inputId == outputId) {
        std::cout << "Нужны две разные существующие КС.\n";
        return;
    }

    int diameter = readInt("Диаметр трубы (500, 700, 1000 или 1400 мм): ");
    if (!allowedDiameter(diameter)) {
        std::cout << "Допустимые диаметры: 500, 700, 1000 и 1400 мм.\n";
        return;
    }

    int pipeId = 0;
    for (const auto& pair : pipes) {
        if (pair.second.getDiameter() == diameter && !network.isPipeUsed(pair.first) &&
            (pipeId == 0 || pair.first < pipeId)) pipeId = pair.first;
    }
    if (pipeId == 0) {
        std::cout << "Свободной трубы этого диаметра нет. Создаём новую.\n";
        std::string name;
        do {
            readLine(std::cin, "Название трубы: ", name);
            if (name.empty()) std::cout << "Название не должно быть пустым.\n";
        } while (name.empty());
        double length = 0;
        readNumber(std::cin, "Длина трубы (км): ", length, true);
        Pipe newPipe(name, length, diameter);
        pipeId = newPipe.getId();
        pipes.emplace(pipeId, std::move(newPipe));
        LOG("add_pipe id=" + std::to_string(pipeId));
    }
    if (network.connect(pipeId, inputId, outputId, pipes, stations)) {
        std::cout << "КС " << inputId << " соединена с КС " << outputId
            << " трубой " << pipeId << ".\n";
    }
}

void showTopologicalOrder(const GasNetwork& network,
    const std::unordered_map<int, CompressorStation>& stations) {
    std::vector<int> order;
    if (!network.topologicalSort(stations, order)) {
        std::cout << "Топологическая сортировка невозможна: в сети есть цикл.\n";
        LOG("topological_sort cycle");
        return;
    }
    if (order.empty()) {
        std::cout << "В сети нет КС.\n";
        return;
    }
    std::cout << "Топологический порядок КС: ";
    for (size_t i = 0; i < order.size(); ++i) {
        if (i != 0) std::cout << " → ";
        std::cout << order[i];
    }
    std::cout << '\n';
    LOG("topological_sort success");
}
