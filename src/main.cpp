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
#include "temperature.h"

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

    // Config laden
    Config config;
    if (!config.load(config_path)) {
        std::cerr << "Failed to load config: " << config_path << std::endl;
        return 1;
    }

    // Logs öffnen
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
               + "%, mem_threshold=" + fmt(config.mem_threshold) + "%"
               + ", temp_sensor=" + (config.temp_sensor_enabled ? "on" : "off"));

    Collector collector;

    // Daten sammeln und loggen
    std::thread collector_thread([&]() {
        while (running) {

            SystemStats stats = collector.collect(); // CPU und RAM nutzung

            std::string msg = "CPU: " + fmt(stats.cpu_usage_percent) + "% | "
                            + "MEM: " + fmt(stats.mem_usage_percent) + "% ("
                            + std::to_string(stats.mem_used_mb) + "/"
                            + std::to_string(stats.mem_total_mb) + " MB)";
            logger.log(msg);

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

            for (int i = 0; i < config.interval_seconds && running; ++i) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        }
    });

    // Optionaler Temperatursensor-Thread
    std::thread temp_thread;
    if (config.temp_sensor_enabled) {
        logger.log("Temperature sensor enabled: range=" + fmt(config.temp_min)
                   + "-" + fmt(config.temp_max) + " C, threshold=" + fmt(config.temp_threshold) + " C");

        temp_thread = std::thread([&]() {
            TemperatureSensor sensor(config.temp_min, config.temp_max);
            while (running) {
                double temp = sensor.read();
                logger.log("TEMP: " + fmt(temp) + " C");

                if (temp > config.temp_threshold) {
                    logger.log("[WARNING] Temperature above threshold: "
                               + fmt(temp) + " C > " + fmt(config.temp_threshold) + " C");
                }

                for (int i = 0; i < config.interval_seconds && running; ++i) {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                }
            }
        });
    }

    collector_thread.join();
    if (temp_thread.joinable()) {
        temp_thread.join();
    }

    logger.log("sysmonitord stopped");
    logger.close();

    return 0;
}
