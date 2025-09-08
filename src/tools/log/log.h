#ifndef TOOLS_LOG_LOG_H__
#define TOOLS_LOG_LOG_H__

#include <fstream>
#include <iostream>
#include <unordered_map>
#include <string>

namespace log {

enum class LogLevel {
    INFO,
    DEBUG,
    ERROR
};

class Logger {
public:
    static inline Logger& GetInstance() {
        static Logger instance_;
        return instance_;
    }

    // Set the log file. If not set, logs will be printed to stdout.
    void SetLogFile(const std::string& filename);

    // Log a message with the specified log level, file, and line number.
    void Log(LogLevel level, const std::string& message, const char* file,
             int line, bool include_errorno = false);

private:
    Logger() {}
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    std::ofstream log_file_;
};

namespace {
    #define RELATIVE_FILE (__builtin_strstr(__FILE__, PROJECT_SOURCE_DIR) ? \
    __FILE__ + sizeof(PROJECT_SOURCE_DIR) - 1 : __FILE__)
} // namespace

#define LOG(level, msg, err) log::Logger::GetInstance().Log(level, msg, RELATIVE_FILE, __LINE__, err)
#define LOG_INFO(msg)   LOG(log::LogLevel::INFO, msg, false)
#define LOG_DEBUG(msg)  LOG(log::LogLevel::DEBUG, msg, false)
#define LOG_ERROR(msg)  LOG(log::LogLevel::ERROR, msg, false)
#define LOG_PERROR(msg) LOG(log::LogLevel::ERROR, msg, true)

} // namespace Log

#endif // TOOLS_LOGGING_LOG_H__
