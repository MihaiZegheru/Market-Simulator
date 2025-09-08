#include "log.h"

#include <cerrno>
#include <chrono>
#include <cstring>
#include <ctime>
#include <iomanip>

namespace log {

namespace {
    using LogLevelTag = std::unordered_map<int, std::string>;

    LogLevelTag log_level_tags = {
        {static_cast<int>(LogLevel::INFO), "INFO"},
        {static_cast<int>(LogLevel::DEBUG), "DEBUG"},
        {static_cast<int>(LogLevel::ERROR), "ERROR"}
    };
} // namespace

void Logger::SetLogFile(const std::string& filename) {
    if (log_file_.is_open()) {
        log_file_.close();
    }
    log_file_.open(filename, std::ios::out | std::ios::app);
    if (!log_file_) {
        std::cerr << "Failed to open log file: " << filename << std::endl;
    }
}

void Logger::Log(LogLevel level, const std::string& message, const char* file,
               int line, bool include_errno) {
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();

    auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count() % 1000;
    std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm now_tm = *std::localtime(&now_time);

    // TODO(b/00015): Add binary logging for performance.

    if (log_file_.is_open()) {
        log_file_ << "[" << std::put_time(&now_tm, "%Y-%m-%d %H:%M:%S") << "." 
                  << std::setfill('0') << std::setw(3) << millis << "] "
                  << "[" << log_level_tags[static_cast<int>(level)] << "] "
                  << file << ":" << line << " - " << message;
    } else {
        std::cout << "[" << std::put_time(&now_tm, "%Y-%m-%d %H:%M:%S") << ":" 
                  << std::setfill('0') << std::setw(3) << millis << "] "
                  << "[" << log_level_tags[static_cast<int>(level)] << "] "
                  << file << ":" << line << " - " << message;
    }
    if (include_errno) {
        if (log_file_.is_open()) {
            log_file_ << strerror(errno) << std::endl;
        } else {
            std::cout << strerror(errno) << std::endl;
        }
    } else {
        if (log_file_.is_open()) {
            log_file_ << std::endl;
        } else {
            std::cout << std::endl;
        }
    }
}
} // namespace Log
