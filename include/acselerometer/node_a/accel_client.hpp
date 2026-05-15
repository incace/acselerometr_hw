#pragma once

#include "acselerometer/common/config.hpp"
#include "acselerometer/common/thread_safe_queue.hpp"
#include "acselerometer/common/types.hpp"
#include "acselerometer/node_a/log_writer.hpp"

#include <atomic>
#include <memory>
#include <thread>

namespace acselerometer {

class AccelClient {
public:
    AccelClient(const NodeAConfig&          config,
                ThreadSafeQueue<AccelData>& sensor_queue,
                LogWriter&                  log_writer);

    ~AccelClient();

    AccelClient(const AccelClient&)            = delete;
    AccelClient& operator=(const AccelClient&) = delete;
    AccelClient(AccelClient&&)                 = delete;
    AccelClient& operator=(AccelClient&&)      = delete;

    void run();

    void stop();

private:

    void try_connect();

    struct Impl;
    std::unique_ptr<Impl> impl_;

    std::atomic<bool> running_{false};
};

}
