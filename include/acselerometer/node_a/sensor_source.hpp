#pragma once

#include "acselerometer/common/types.hpp"
#include "acselerometer/common/thread_safe_queue.hpp"

#include <atomic>
#include <memory>
#include <thread>

namespace acselerometer {

class SensorSource {
public:
    explicit SensorSource(ThreadSafeQueue<AccelData>& output_queue,
                          int frequency_hz = DEFAULT_SENSOR_HZ);

    ~SensorSource();

    SensorSource(const SensorSource&)            = delete;
    SensorSource& operator=(const SensorSource&) = delete;
    SensorSource(SensorSource&&)                 = delete;
    SensorSource& operator=(SensorSource&&)      = delete;

    void start();

    void stop();

    bool is_running() const noexcept { return running_.load(); }

private:

    void run();

    ThreadSafeQueue<AccelData>& queue_;
    int                          frequency_hz_;
    std::atomic<bool>            running_{false};
    std::thread                  thread_;
};

}
