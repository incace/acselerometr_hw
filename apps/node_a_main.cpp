#include "acselerometer/common/config.hpp"
#include "acselerometer/common/logger.hpp"
#include "acselerometer/common/thread_safe_queue.hpp"
#include "acselerometer/common/types.hpp"
#include "acselerometer/node_a/accel_client.hpp"
#include "acselerometer/node_a/log_writer.hpp"
#include "acselerometer/node_a/sensor_source.hpp"

#include <atomic>
#include <csignal>
#include <chrono>
#include <exception>
#include <thread>

namespace {

std::atomic<bool> g_stop_requested{false};

void handle_signal(int) {
    g_stop_requested.store(true);
}

}

int main(int argc, char** argv) {
    using namespace acselerometer;

    const std::string config_path = argc > 1 ? argv[1] : "configs/node_a.conf";
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    try {
        auto config = ConfigLoader::load_node_a(config_path);
        ThreadSafeQueue<AccelData> queue;
        LogWriter writer(config.log_file);
        SensorSource sensor(queue, config.sensor_frequency_hz);
        AccelClient client(config, queue, writer);

        sensor.start();

        std::thread client_thread([&client]() {
            client.run();
        });

        while (!g_stop_requested.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }

        sensor.stop();
        client.stop();
        client_thread.join();
        return 0;
    } catch (const std::exception& ex) {
        LOG_ERROR("node_a.main", ex.what());
        return 1;
    }
}
