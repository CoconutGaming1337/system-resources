#include <iostream>
#include <csignal>
#include <atomic>
#include <thread>
#include <chrono>
#include <sstream>
#include <iomanip>

#include "config.h"
#include "collector.h"
#include "logger.h"

// Hilfsfunktion: Zahl mit einer Nachkommastelle als String
static std::string fmt(double val, int precision = 1) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << val;
    return oss.str();
}

// Flag, das anzeigt ob der Daemon laufen soll (atomic = thread-sicher)
static std::atomic<bool> running{true};

// Wird aufgerufen wenn SIGTERM oder SIGINT empfangen wird
void signal_handler(int signum) {
    if (signum == SIGTERM || signum == SIGINT) {
        running = false;
    }
}

int main(int argc, char* argv[]) {
    // Standard-Pfad zur Konfigurationsdatei, kann per Argument ueberschrieben werden
    std::string config_path = "/etc/sysmonitord/config.conf";
    if (argc > 1) {
        config_path = argv[1];
    }

    // Konfiguration aus Datei laden
    Config config;
    if (!config.load(config_path)) {
        std::cerr << "Failed to load config: " << config_path << std::endl;
        return 1;
    }

    // Log-Datei oeffnen
    Logger logger(config.log_path);
    if (!logger.open()) {
        std::cerr << "Failed to open log file: " << config.log_path << std::endl;
        return 1;
    }

    // Signal-Handler fuer kontrolliertes Beenden registrieren
    std::signal(SIGTERM, signal_handler);
    std::signal(SIGINT, signal_handler);

    logger.log("sysmonitord started");
    logger.log("Config loaded: interval=" + std::to_string(config.interval_seconds)
               + "s, cpu_threshold=" + fmt(config.cpu_threshold)
               + "%, mem_threshold=" + fmt(config.mem_threshold) + "%");

    Collector collector;

    // Zweiter Thread: sammelt Daten und schreibt ins Log
    std::thread collector_thread([&]() {
        while (running) {
            // CPU und RAM auslesen
            SystemStats stats = collector.collect();

            // Werte ins Log schreiben
            std::string msg = "CPU: " + fmt(stats.cpu_usage_percent) + "% | "
                            + "MEM: " + fmt(stats.mem_usage_percent) + "% ("
                            + std::to_string(stats.mem_used_mb) + "/"
                            + std::to_string(stats.mem_total_mb) + " MB)";
            logger.log(msg);

            // Warnung wenn Schwellwert ueberschritten
            if (stats.cpu_usage_percent > config.cpu_threshold) {
                logger.log("[WARNING] CPU usage above threshold: "
                           + fmt(stats.cpu_usage_percent) + "% > "
                           + fmt(config.cpu_threshold) + "%");
            }
            if (stats.mem_usage_percent > config.mem_threshold) {
                logger.log("[WARNING] Memory usage above threshold: "
                           + fmt(stats.mem_usage_percent) + "% > "
                           + fmt(config.mem_threshold) + "%");
            }

            // Warte das konfigurierte Intervall, pruefe jede Sekunde ob wir stoppen sollen
            for (int i = 0; i < config.interval_seconds && running; ++i) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        }
    });

    // Warten bis der Collector-Thread fertig ist
    collector_thread.join();

    logger.log("sysmonitord stopped");
    logger.close();

    return 0;
}
