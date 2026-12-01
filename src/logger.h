#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <ctime>
#include <iomanip>
#include <sstream>

class Logger {
public:
    explicit Logger(const std::string& path) : path_(path) {}

    bool open() {
        file_.open(path_, std::ios::app);
        return file_.is_open();
    }

    // Nachricht mit Zeitstempel
    void log(const std::string& message) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (file_.is_open()) {
            file_ << timestamp() << " " << message << std::endl;
        }
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (file_.is_open()) {
            file_.close();
        }
    }

private:
    std::string path_;
    std::ofstream file_;
    std::mutex mutex_;

    // Zeitstempel [YYYY-MM-DD HH:MM:SS]
    std::string timestamp() {
        auto now = std::time(nullptr);
        auto* tm = std::localtime(&now);
        std::ostringstream oss;
        oss << std::put_time(tm, "[%Y-%m-%d %H:%M:%S]");
        return oss.str();
    }
};

#endif
