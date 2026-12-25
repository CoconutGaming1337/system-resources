#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>

struct Config {
    // Fallback Werte, falls keine Config-Datei vorhanden ist
    int interval_seconds = 5;
    double cpu_threshold = 80.0;
    double mem_threshold = 90.0;
    std::string log_path = "/var/log/sysmonitord.log";

    // Simulierter Temperatursensor Fallback Werte
    bool temp_sensor_enabled = false;
    double temp_min = 20.0;         
    double temp_max = 45.0;
    double temp_threshold = 40.0;

    // Config einlesen aus Datei
    bool load(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            return false;
        }

        std::string line;
        while (std::getline(file, line)) {
            line.erase(0, line.find_first_not_of(" \t"));
            if (line.empty() || line[0] == '#') {
                continue;
            }

            // Key/Values trennen, einsetzen
            auto pos = line.find('=');
            if (pos == std::string::npos) {
                continue;
            }
            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);

            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));

            if (key == "interval") {
                interval_seconds = std::stoi(value);
            } else if (key == "cpu_threshold") {
                cpu_threshold = std::stod(value);
            } else if (key == "mem_threshold") {
                mem_threshold = std::stod(value);
            } else if (key == "log_path") {
                log_path = value;
            } else if (key == "temp_sensor_enabled") {
                temp_sensor_enabled = (value == "true" || value == "1");
            } else if (key == "temp_min") {
                temp_min = std::stod(value);
            } else if (key == "temp_max") {
                temp_max = std::stod(value);
            } else if (key == "temp_threshold") {
                temp_threshold = std::stod(value);
            }
        }

        return true;
    }
};

#endif
