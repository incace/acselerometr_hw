#include "acselerometer/common/logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>

namespace acselerometer {

struct Logger::Impl {
    LogLevel level{LogLevel::INFO};
    std::mutex mutex;
};

namespace {

const char* to_string(LogLevel level) {
    switch (level) {
    case LogLevel::DEBUG: return "DEBUG";
    case LogLevel::INFO: return "INFO";
    case LogLevel::WARN: return "WARN";
    case LogLevel::ERROR: return "ERROR";
    }
    return "UNKNOWN";
}

std::string timestamp_utc() {
    using clock = std::chrono::system_clock;
    const auto now = clock::now();
    const auto time_t_now = clock::to_time_t(now);
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;

    std::tm tm{};
#if defined(_WIN32)
    gmtime_s(&tm, &time_t_now);
#else
    gmtime_r(&time_t_now, &tm);
#endif

    std::ostringstream stream;
    stream << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S")
           << '.'
           << std::setw(3) << std::setfill('0') << milliseconds.count()
           << 'Z';
    return stream.str();
}

}

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

Logger::Logger() : impl_(std::make_unique<Impl>()) {}

Logger::~Logger() = default;

void Logger::set_level(LogLevel level) {
    std::lock_guard lock(impl_->mutex);
    impl_->level = level;
}

LogLevel Logger::level() const {
    std::lock_guard lock(impl_->mutex);
    return impl_->level;
}

void Logger::log(LogLevel level, const std::string& component, const std::string& msg) {
    std::lock_guard lock(impl_->mutex);
    if (static_cast<int>(level) < static_cast<int>(impl_->level)) {
        return;
    }

    std::cerr << timestamp_utc()
              << " [" << to_string(level) << "] "
              << "[" << component << "] "
              << msg
              << '\n';
}

}
