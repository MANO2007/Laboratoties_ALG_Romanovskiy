#pragma once
#include "Pipe.h"
#include "CompressorStation.h"
#include <cmath>
#include <unordered_map>
#include <sstream>
#include <vector>

class InputClosed {};
class Logger {
public:
    Logger();
    ~Logger();
};

void writeLog(const std::string& file, int line, const std::string& function,
    const std::string& message);
#define LOG(message) writeLog(__FILE__, __LINE__, __func__, (message))

bool readLine(std::istream& input, const std::string& prompt, std::string& text,
    bool interactive = true);
int readInt(const std::string& prompt);
double readDouble(const std::string& prompt);
std::vector<int> findPipes(const std::unordered_map<int, Pipe>& pipes);
std::vector<int> findStations(const std::unordered_map<int, CompressorStation>& stations);

template <typename T>
bool readNumber(std::istream& input, const std::string& prompt, T& value,
    bool positive = false, bool interactive = true) {
    std::string text;
    while (readLine(input, prompt, text, interactive)) {
        std::istringstream number(text);
        T result{};
        if (number >> result) {
            number >> std::ws;
            if (number.eof() && std::isfinite(result) && (!positive || result > 0)) {
                value = result;
                return true;
            }
        }
        if (!interactive) {
            input.setstate(std::ios::failbit);
            return false;
        }
        LOG("invalid_number value=" + text);
        std::cout << (positive ? "Ошибка! Введите положительное число.\n" : "Ошибка! Введите число.\n");
    }
    return false;
}
