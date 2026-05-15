#include "acselerometer/node_a/sensor_source.hpp"

#include "acselerometer/common/logger.hpp"

#include <chrono>
#include <cmath>

namespace acselerometer {

namespace {

int64_t now_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

}

SensorSource::SensorSource(ThreadSafeQueue<AccelData>& output_queue, int frequency_hz)
    : queue_(output_queue),
      frequency_hz_(frequency_hz > 0 ? frequency_hz : DEFAULT_SENSOR_HZ) {}

SensorSource::~SensorSource() {
    stop();
}

void SensorSource::start() {
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) {
        return;
    }

    thread_ = std::thread(&SensorSource::run, this);
    LOG_INFO("node_a.sensor", "sensor source started");
}

void SensorSource::stop() {
    if (!running_.exchange(false)) {
        return;
    }

    if (thread_.joinable()) {
        thread_.join();
    }
    LOG_INFO("node_a.sensor", "sensor source stopped");
}

void SensorSource::run() {
    using clock = std::chrono::steady_clock;
    const auto period = std::chrono::milliseconds(1000 / frequency_hz_);
    const auto start_time = clock::now();
    std::size_t sample_index = 0;

    while (running_.load()) {
        const auto elapsed = std::chrono::duration_cast<std::chrono::duration<double>>(
            clock::now() - start_time);

        AccelData data;
        data.timestamp = now_ms();
        data.x = 1.1f * std::sin(static_cast<float>(elapsed.count() * 2.0));
        data.y = 9.807f + 0.25f * std::cos(static_cast<float>(elapsed.count() * 1.3));
        data.z = 0.8f * std::sin(static_cast<float>(elapsed.count() * 0.7));

        if ((sample_index % 25) < 2) {

            data.x = 0.0f;
            data.y = 9.807f;
            data.z = 0.0f;
        }

        try {
            queue_.push(data);
        } catch (const std::exception& ex) {
            LOG_WARN("node_a.sensor", std::string("queue push failed: ") + ex.what());
            break;
        }

        ++sample_index;
        std::this_thread::sleep_for(period);
    }
}

}
