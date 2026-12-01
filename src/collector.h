#ifndef COLLECTOR_H
#define COLLECTOR_H

#include <string>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>

// Speichert die gesammelten Systemdaten
struct SystemStats {
    double cpu_usage_percent = 0.0;
    double mem_usage_percent = 0.0;
    long mem_total_mb = 0;
    long mem_used_mb = 0;
};

class Collector {
public:
    // Liest CPU und RAM aus und gibt die Werte zurueck
    SystemStats collect() {
        SystemStats stats;
        stats.cpu_usage_percent = read_cpu();
        read_memory(stats);
        return stats;
    }

private:
    // Vorherige Werte fuer CPU-Berechnung (Differenz zwischen zwei Messungen)
    long prev_idle_ = 0;
    long prev_total_ = 0;

    // Liest CPU-Auslastung aus /proc/stat
    double read_cpu() {
        std::ifstream file("/proc/stat");
        if (!file.is_open()) return -1.0;

        // Erste Zeile enthaelt die CPU-Gesamtwerte
        std::string line;
        std::getline(file, line);

        std::istringstream iss(line);
        std::string cpu_label;
        iss >> cpu_label; // "cpu" ueberspringen

        // Einzelne Zeitwerte einlesen
        long user, nice, system, idle, iowait, irq, softirq, steal;
        iss >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;

        long idle_time = idle + iowait;
        long total_time = user + nice + system + idle + iowait + irq + softirq + steal;

        // Differenz zur letzten Messung berechnen
        long idle_diff = idle_time - prev_idle_;
        long total_diff = total_time - prev_total_;

        // Aktuelle Werte fuer naechste Messung merken
        prev_idle_ = idle_time;
        prev_total_ = total_time;

        if (total_diff == 0) return 0.0;

        // CPU-Auslastung = Anteil der nicht-idle Zeit
        double usage = 100.0 * (1.0 - static_cast<double>(idle_diff) / total_diff);
        return static_cast<int>(usage * 10) / 10.0;
    }

    // Liest Arbeitsspeicher-Auslastung aus /proc/meminfo
    void read_memory(SystemStats& stats) {
        std::ifstream file("/proc/meminfo");
        if (!file.is_open()) return;

        long mem_total = 0, mem_available = 0;
        std::string line;

        // Zeile fuer Zeile nach MemTotal und MemAvailable suchen
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string key;
            long value;
            iss >> key >> value;

            if (key == "MemTotal:") {
                mem_total = value;
            } else if (key == "MemAvailable:") {
                mem_available = value;
            }
        }

        // Werte von KB in MB umrechnen
        stats.mem_total_mb = mem_total / 1024;
        long mem_used = mem_total - mem_available;
        stats.mem_used_mb = mem_used / 1024;

        // Prozentuale Auslastung berechnen
        if (mem_total > 0) {
            stats.mem_usage_percent = 100.0 * mem_used / mem_total;
            stats.mem_usage_percent = static_cast<int>(stats.mem_usage_percent * 10) / 10.0;
        }
    }
};

#endif
