#pragma once

#include "acselerometer/common/types.hpp"

#include <fstream>
#include <mutex>
#include <string>

namespace acselerometer {

class LogWriter {
public:
    explicit LogWriter(const std::string& file_path);

    ~LogWriter();
    LogWriter(const LogWriter&)             = delete;
    LogWriter& operator=(const LogWriter&)  = delete;
    LogWriter(LogWriter&& other) noexcept;
    LogWriter& operator=(LogWriter&& other) noexcept;

    void write(const AccelResult& result);

    const std::string& path() const noexcept { return path_; }

private:
    std::string   path_;
    std::ofstream file_;
    std::mutex    mutex_;
};

}
