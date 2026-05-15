#pragma once

#include "acselerometer/common/config.hpp"

#include <memory>

namespace acselerometer {

class AccelService {
public:
    explicit AccelService(const NodeBConfig& config);
    ~AccelService();

    AccelService(const AccelService&)            = delete;
    AccelService& operator=(const AccelService&) = delete;
    AccelService(AccelService&&)                 = delete;
    AccelService& operator=(AccelService&&)      = delete;

    void start();
    void wait();
    void shutdown();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
