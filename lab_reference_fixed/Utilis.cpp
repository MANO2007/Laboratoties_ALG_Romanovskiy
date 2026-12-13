#include "Utils.h"
#include <chrono>
#include <iomanip>
#include <stdexcept>

namespace {
std::ofstream& logStream() {
    static std::ofstream file;
    return file;
}

void writeUtcTime(std::ostream& output) {
    long long seconds = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    long long days = seconds / 86400;
    long long secondsOfDay = seconds % 86400;
    if (secondsOfDay < 0) {
        secondsOfDay += 86400;
        --days;
    }

    // Перевод числа дней от 1970-01-01 в год, месяц и день без указателей.
    long long z = days + 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    long long dayOfEra = z - era * 146097;
    long long yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 -
        dayOfEra / 146096) / 365;
    long long year = yearOfEra + era * 400;
    long long dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 -
        yearOfEra / 100);
    long long monthPart = (5 * dayOfYear + 2) / 153;
    long long day = dayOfYear - (153 * monthPart + 2) / 5 + 1;
    long long month = monthPart + (monthPart < 10 ? 3 : -9);
    if (month <= 2) ++year;

    output << std::setfill('0') << std::setw(4) << year << '-'
        << std::setw(2) << month << '-' << std::setw(2) << day << ' '
        << std::setw(2) << secondsOfDay / 3600 << ':'
        << std::setw(2) << (secondsOfDay / 60) % 60 << ':'
        << std::setw(2) << secondsOfDay % 60 << " UTC";
}
}

Logger::Logger() {
    logStream().open("log.txt", std::ios::app);
    if (!logStream()) throw std::runtime_error("Не удалось открыть log.txt");
}

Logger::~Logger() {
    logStream().close();
}

void writeLog(const std::string& file, int line, const std::string& function,
    const std::string& message) {
    writeUtcTime(logStream());
    logStream() << " | " << file << ':' << line << " | " << function
        << " | " << message << std::endl;
    if (!logStream()) throw std::runtime_error("Не удалось записать log.txt");
}

bool readLine(std::istream& input, const std::string& prompt, std::string& text,
    bool interactive) {
    if (interactive) std::cout << prompt;
    if (!std::getline(input, text)) {
        if (interactive) throw InputClosed{};
        return false;
    }
    if (interactive) {
        std::string label = prompt;
        for (char& ch : label) {
            if (ch == '\n' || ch == '\r') ch = ' ';
        }
        LOG("input prompt=" + label + " value=" + text);
    }
    return true;
}

int readInt(const std::string& prompt) {
    int value{};
    readNumber(std::cin, prompt, value);
    return value;
}

double readDouble(const std::string& prompt) {
    double value{};
    readNumber(std::cin, prompt, value);
    return value;
}

std::vector<int> findPipes(const std::unordered_map<int, Pipe>& pipes) {
    std::vector<int> foundIds;
    int choice = readInt("Искать по названию-1, по ремонту-2: ");

    if (choice == 1) {
        std::string query;
        readLine(std::cin, "Введите название: ", query);
        for (const auto& pair : pipes) {
            if (pair.second.matchesName(query)) {
                foundIds.push_back(pair.first);
            }
        }
    }
    else if (choice == 2) {
        int state = readInt("Искать в ремонте? (1 - да, 0 - нет): ");
        for (const auto& pair : pipes) {
            if (pair.second.matchesRepair(state)) {
                foundIds.push_back(pair.first);
            }
        }
    }
    return foundIds;
}

std::vector<int> findStations(const std::unordered_map<int, CompressorStation>& stations) {
    std::vector<int> foundIds;
    int choice = readInt("Искать по названию-1, по проценту-2: ");

    if (choice == 1) {
        std::string query;
        readLine(std::cin, "Введите название: ", query);
        for (const auto& pair : stations) {
            if (pair.second.matchesName(query)) {
                foundIds.push_back(pair.first);
            }
        }
    }
    else if (choice == 2) {
        double percent = readDouble("Введите минимальный процент: ");
        for (const auto& pair : stations) {
            if (pair.second.matchesIdlePercent(percent)) {
                foundIds.push_back(pair.first);
            }
        }
    }
    return foundIds;
}
