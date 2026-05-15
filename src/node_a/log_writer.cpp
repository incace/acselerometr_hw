#include "acselerometer/node_a/log_writer.hpp"

#include <filesystem>
#include <stdexcept>

namespace acselerometer {

LogWriter::LogWriter(const std::string& file_path) : path_(file_path) {
    if (const auto parent = std::filesystem::path(path_).parent_path(); !parent.empty()) {
        std::filesystem::create_directories(parent);
    }

    file_.open(path_, std::ios::out | std::ios::app);
    if (!file_) {
        throw std::runtime_error("failed to open log file: " + path_);
    }
}

LogWriter::~LogWriter() = default;

LogWriter::LogWriter(LogWriter&& other) noexcept
    : path_(std::move(other.path_)),
      file_(std::move(other.file_)) {}

LogWriter& LogWriter::operator=(LogWriter&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    std::scoped_lock lock(mutex_, other.mutex_);
    path_ = std::move(other.path_);
    file_ = std::move(other.file_);
    return *this;
}

void LogWriter::write(const AccelResult& result) {
    std::lock_guard lock(mutex_);
    file_ << result.timestamp << ' ' << result.module << '\n';
    file_.flush();
}

}
