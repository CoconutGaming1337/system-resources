#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>

struct Config {
    int interval_seconds = 5;       // Wie oft gemessen wird (Sekunden)
    double cpu_threshold = 80.0;    // Ab wann CPU-Warnung (Prozent)
    double mem_threshold = 90.0;    // Ab wann RAM-Warnung (Prozent)
    std::string log_path = "/var/log/sysmonitord.log";

    // Liest die Konfigurationsdatei ein
    bool load(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            return false;
        }

        std::string line;
        while (std::getline(file, line)) {
            // Leerzeichen am Anfang entfernen
            line.erase(0, line.find_first_not_of(" \t"));

            // Leere Zeilen und Kommentare ueberspringen
            if (line.empty() || line[0] == '#') {
                continue;
            }

            // Zeile am '=' aufteilen in Key und Value
            auto pos = line.find('=');
            if (pos == std::string::npos) {
                continue;
            }

            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);

            // Leerzeichen um Key und Value entfernen
            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));

            // Wert dem richtigen Feld zuweisen
            if (key == "interval") {
                interval_seconds = std::stoi(value);
            } else if (key == "cpu_threshold") {
                cpu_threshold = std::stod(value);
            } else if (key == "mem_threshold") {
                mem_threshold = std::stod(value);
            } else if (key == "log_path") {
                log_path = value;
            }
        }

        return true;
    }
};

#endif
