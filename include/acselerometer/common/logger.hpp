#pragma once

#include <memory>
#include <string>

namespace acselerometer {

enum class LogLevel : int {
    DEBUG = 0,
    INFO  = 1,
    WARN  = 2,
    ERROR = 3
};

class Logger {
public:

    static Logger& instance();

    void set_level(LogLevel level);
    LogLevel level() const;

    void log(LogLevel level, const std::string& component, const std::string& msg);

    Logger(const Logger&)             = delete;
    Logger& operator=(const Logger&)  = delete;
    Logger(Logger&&)                  = delete;
    Logger& operator=(Logger&&)       = delete;

    ~Logger();

private:
    Logger();

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

#define ACCEL_LOG(level, component, msg) \
    ::acselerometer::Logger::instance().log(level, component, msg)

#define LOG_DEBUG(component, msg) \
    ACCEL_LOG(::acselerometer::LogLevel::DEBUG, component, msg)

#define LOG_INFO(component, msg) \
    ACCEL_LOG(::acselerometer::LogLevel::INFO, component, msg)

#define LOG_WARN(component, msg) \
    ACCEL_LOG(::acselerometer::LogLevel::WARN, component, msg)

#define LOG_ERROR(component, msg) \
    ACCEL_LOG(::acselerometer::LogLevel::ERROR, component, msg)

}
