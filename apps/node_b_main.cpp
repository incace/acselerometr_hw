#include "acselerometer/common/config.hpp"
#include "acselerometer/common/logger.hpp"
#include "acselerometer/node_b/accel_service.hpp"

#include <atomic>
#include <csignal>
#include <chrono>
#include <thread>

namespace {

std::atomic<bool> g_stop_requested{false};

void handle_signal(int) {
    g_stop_requested.store(true);
}

}

int main(int argc, char** argv) {
    using namespace acselerometer;

    const std::string config_path = argc > 1 ? argv[1] : "configs/node_b.conf";
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    try {
        const auto config = ConfigLoader::load_node_b(config_path);
        AccelService service(config);
        service.start();

        while (!g_stop_requested.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }

        service.shutdown();
        return 0;
    } catch (const std::exception& ex) {
        LOG_ERROR("node_b.main", ex.what());
        return 1;
    }
}
