#include "acselerometer/common/config.hpp"
#include "acselerometer/common/logger.hpp"
#include "acselerometer/server/accel_server.hpp"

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

    const std::string config_path = argc > 1 ? argv[1] : "configs/server.conf";
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    try {
        const auto config = ConfigLoader::load_server(config_path);
        AccelServer server(config);
        server.start();

        while (!g_stop_requested.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }

        server.shutdown();
        return 0;
    } catch (const std::exception& ex) {
        LOG_ERROR("server.main", ex.what());
        return 1;
    }
}
