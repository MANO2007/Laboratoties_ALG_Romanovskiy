#include "GasNetwork.h"
#include "Utils.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <string>
#include <utility>

namespace {
// В качестве веса берём длину. Ремонтируемую трубу нельзя использовать в пути.
double pipeWeight(const Pipe& pipe) {
    if (pipe.isRepairing() || !std::isfinite(pipe.getLength()) || pipe.getLength() <= 0)
        return std::numeric_limits<double>::infinity();
    return pipe.getLength();
}

// Условные целые единицы потока. Диаметр задан в мм, длина — в км.
long long pipeCapacity(const Pipe& pipe) {
    if (!std::isfinite(pipeWeight(pipe)) || !std::isfinite(pipe.getDiameter()) ||
        pipe.getDiameter() <= 0) return 0;
    const double diameterM = pipe.getDiameter() / 1000.0;
    const double lengthM = pipe.getLength() * 1000.0;
    const double value = 1000000.0 * std::sqrt(std::pow(diameterM, 5) / lengthM);
    if (!std::isfinite(value) || value <= 0) return 0;
    if (value >= static_cast<double>(std::numeric_limits<long long>::max()) / 2)
        return std::numeric_limits<long long>::max();
    return std::max(1LL, static_cast<long long>(std::llround(value)));
}

bool validEndpoints(int sourceId, int targetId,
    const std::unordered_map<int, CompressorStation>& stations) {
    return sourceId != targetId && stations.count(sourceId) && stations.count(targetId);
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
        !std::isfinite(pipes.at(pipeId).getDiameter()) ||
        pipes.at(pipeId).getDiameter() <= 0 ||
        !std::isfinite(pipes.at(pipeId).getLength()) ||
        pipes.at(pipeId).getLength() <= 0) {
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

ShortestPathResult GasNetwork::shortestPath(int sourceId, int targetId,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations) const {
    ShortestPathResult result;
    if (!validEndpoints(sourceId, targetId, stations)) return result;

    std::unordered_map<int, std::vector<Connection>> outgoing;
    for (const auto& pair : connections) {
        const Connection& edge = pair.second;
        auto pipe = pipes.find(edge.pipeId);
        if (pipe != pipes.end() && std::isfinite(pipeWeight(pipe->second)))
            outgoing[edge.inputStationId].push_back(edge);
    }

    using QueueItem = std::pair<double, int>;
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> queue;
    std::unordered_map<int, double> distance;
    std::unordered_map<int, std::pair<int, int>> previous;
    distance[sourceId] = 0;
    queue.push({0, sourceId});
    while (!queue.empty()) {
        const auto [currentDistance, stationId] = queue.top();
        queue.pop();
        if (currentDistance > distance.at(stationId)) continue;
        if (stationId == targetId) break;
        for (const Connection& edge : outgoing[stationId]) {
            const double candidate = currentDistance + pipeWeight(pipes.at(edge.pipeId));
            auto known = distance.find(edge.outputStationId);
            if (known == distance.end() || candidate < known->second) {
                distance[edge.outputStationId] = candidate;
                previous[edge.outputStationId] = {stationId, edge.pipeId};
                queue.push({candidate, edge.outputStationId});
            }
        }
    }
    if (!distance.count(targetId)) return result;
    result.found = true;
    result.lengthKm = distance.at(targetId);
    for (int id = targetId; id != sourceId; id = previous.at(id).first) {
        result.stationIds.push_back(id);
        result.pipeIds.push_back(previous.at(id).second);
    }
    result.stationIds.push_back(sourceId);
    std::reverse(result.stationIds.begin(), result.stationIds.end());
    std::reverse(result.pipeIds.begin(), result.pipeIds.end());
    return result;
}

long long GasNetwork::maximumFlow(int sourceId, int targetId,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations) const {
    if (!validEndpoints(sourceId, targetId, stations)) return 0;
    std::unordered_map<int, std::unordered_map<int, long long>> residual;
    for (const auto& pair : connections) {
        const Connection& edge = pair.second;
        auto pipe = pipes.find(edge.pipeId);
        if (pipe == pipes.end()) continue;
        // Ограничение защищает суммы и обратные остаточные рёбра от переполнения.
        const long long capacity = std::min(pipeCapacity(pipe->second),
            std::numeric_limits<long long>::max() / static_cast<long long>(pipes.size() + 1));
        if (capacity == 0) continue;
        long long& total = residual[edge.inputStationId][edge.outputStationId];
        if (capacity > std::numeric_limits<long long>::max() - total)
            total = std::numeric_limits<long long>::max();
        else total += capacity;
        residual[edge.outputStationId][edge.inputStationId] += 0;
    }

    long long flow = 0;
    while (true) {
        std::queue<int> queue;
        std::unordered_map<int, int> parent;
        parent[sourceId] = sourceId;
        queue.push(sourceId);
        while (!queue.empty() && !parent.count(targetId)) {
            int current = queue.front();
            queue.pop();
            for (const auto& edge : residual[current]) {
                if (edge.second > 0 && !parent.count(edge.first)) {
                    parent[edge.first] = current;
                    queue.push(edge.first);
                }
            }
        }
        if (!parent.count(targetId)) break;
        long long added = std::numeric_limits<long long>::max();
        for (int id = targetId; id != sourceId; id = parent.at(id))
            added = std::min(added, residual[parent.at(id)][id]);
        for (int id = targetId; id != sourceId; id = parent.at(id)) {
            residual[parent.at(id)][id] -= added;
            residual[id][parent.at(id)] += added;
        }
        flow += added;
    }
    return flow;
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

    double diameter = 0;
    readNumber(std::cin, "Диаметр трубы (мм): ", diameter, true);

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

void showShortestPath(const GasNetwork& network,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations) {
    int sourceId = readInt("ID начальной КС: ");
    int targetId = readInt("ID конечной КС: ");
    if (!validEndpoints(sourceId, targetId, stations)) {
        std::cout << "Нужны две разные существующие КС.\n";
        return;
    }
    ShortestPathResult path = network.shortestPath(sourceId, targetId, pipes, stations);
    if (!path.found) {
        std::cout << "Путь не найден.\n";
        return;
    }
    std::cout << "Кратчайший путь: КС " << path.stationIds.front();
    for (size_t i = 0; i < path.pipeIds.size(); ++i)
        std::cout << " --[труба " << path.pipeIds[i] << "]--> КС " << path.stationIds[i + 1];
    std::cout << "\nОбщая длина: " << path.lengthKm << " км\n";
}

void showMaximumFlow(const GasNetwork& network,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations) {
    int sourceId = readInt("ID начальной КС: ");
    int targetId = readInt("ID конечной КС: ");
    if (!validEndpoints(sourceId, targetId, stations)) {
        std::cout << "Нужны две разные существующие КС.\n";
        return;
    }
    std::cout << "Максимальный поток: "
        << network.maximumFlow(sourceId, targetId, pipes, stations)
        << " условных единиц\n";
}
