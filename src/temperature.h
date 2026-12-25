#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include <random>
#include <string>
#include <sstream>
#include <iomanip>

// Simulierter Temperatursensor
class TemperatureSensor {
public:
    TemperatureSensor(double min_temp, double max_temp)
        : gen_(std::random_device{}()),
          dist_(min_temp, max_temp) {}

    // Zufaellige Temperatur im konfigurierten Bereich erzeugen
    double read() {
        double val = dist_(gen_);
        return static_cast<int>(val * 10) / 10.0;
    }

private:
    std::mt19937 gen_;
    std::uniform_real_distribution<double> dist_;
};

#endif
