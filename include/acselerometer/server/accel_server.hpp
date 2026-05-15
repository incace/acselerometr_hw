#pragma once

#include "acselerometer/common/config.hpp"
#include "acselerometer/server/duplicate_filter.hpp"

#include <memory>
#include <string>

namespace acselerometer {

class AccelServer {
public:
    explicit AccelServer(const ServerConfig& config);
    ~AccelServer();

    AccelServer(const AccelServer&)            = delete;
    AccelServer& operator=(const AccelServer&) = delete;
    AccelServer(AccelServer&&)                 = delete;
    AccelServer& operator=(AccelServer&&)      = delete;

    void start();

    void wait();

    void shutdown();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
