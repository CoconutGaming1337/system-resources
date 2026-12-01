#ifndef COLLECTOR_H
#define COLLECTOR_H

#include <string>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>

// Systemdaten speichern
struct SystemStats {
    double cpu_usage_percent = 0.0;
    double mem_usage_percent = 0.0;
    long mem_total_mb = 0;
    long mem_used_mb = 0;
};

class Collector {
public:
    SystemStats collect() {
        SystemStats stats;
        stats.cpu_usage_percent = read_cpu();
        read_memory(stats);
        return stats;
    }

private:
    // Vorherige Werte (CPU), um die Differenz zu berechnen
    long prev_idle_ = 0;
    long prev_total_ = 0;

    // CPU Auslastung
    double read_cpu() {
        std::ifstream file("/proc/stat");
        if (!file.is_open()) return -1.0;

        // CPU-Gesamtwerte
        std::string line;
        std::getline(file, line);

        std::istringstream iss(line);
        std::string cpu_label;
        iss >> cpu_label;

        // CPU Zeitwerte
        long user, nice, system, idle, iowait, irq, softirq, steal;
        iss >> user >> nice >> system >> idle >> iowait >> irq >> softirq >> steal;

        long idle_time = idle + iowait;
        long total_time = user + nice + system + idle + iowait + irq + softirq + steal;

        long idle_diff = idle_time - prev_idle_;
        long total_diff = total_time - prev_total_;

        prev_idle_ = idle_time;
        prev_total_ = total_time;

        if (total_diff == 0) return 0.0;

        // CPU-Auslastung = Anteil der nicht-idle Zeit
        double usage = 100.0 * (1.0 - static_cast<double>(idle_diff) / total_diff);
        return static_cast<int>(usage * 10) / 10.0;
    }

    // Arbeitsspeicherauslastung
    void read_memory(SystemStats& stats) {
        std::ifstream file("/proc/meminfo");
        if (!file.is_open()) return;

        long mem_total = 0, mem_available = 0;
        std::string line;

        // MemTotal und MemAvailable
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

        // KB in MB
        stats.mem_total_mb = mem_total / 1024;
        long mem_used = mem_total - mem_available;
        stats.mem_used_mb = mem_used / 1024;

        // Prozentuale Werte
        if (mem_total > 0) {
            stats.mem_usage_percent = 100.0 * mem_used / mem_total;
            stats.mem_usage_percent = static_cast<int>(stats.mem_usage_percent * 10) / 10.0;
        }
    }
};

#endif
