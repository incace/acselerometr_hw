#include "acselerometer/node_a/accel_client.hpp"

#include "acselerometer/common/grpc_tls.hpp"
#include "acselerometer/common/logger.hpp"

#include "accelerometer.grpc.pb.h"

#include <grpcpp/client_context.h>
#include <grpcpp/create_channel.h>

#include <algorithm>
#include <chrono>
#include <thread>

namespace acselerometer {

struct AccelClient::Impl {
    NodeAConfig config;
    ThreadSafeQueue<AccelData>& sensor_queue;
    LogWriter& log_writer;
    std::shared_ptr<grpc::Channel> channel;
    std::unique_ptr<AccelerometerService::Stub> stub;

    Impl(const NodeAConfig& config_value,
         ThreadSafeQueue<AccelData>& queue_value,
         LogWriter& writer_value)
        : config(config_value),
          sensor_queue(queue_value),
          log_writer(writer_value) {}
};

AccelClient::AccelClient(const NodeAConfig& config,
                         ThreadSafeQueue<AccelData>& sensor_queue,
                         LogWriter& log_writer)
    : impl_(std::make_unique<Impl>(config, sensor_queue, log_writer)) {}

AccelClient::~AccelClient() = default;

void AccelClient::run() {
    running_.store(true);
    int backoff_seconds = 1;

    while (running_.load()) {
        try {
            try_connect();
            backoff_seconds = 1;
        } catch (const std::exception& ex) {
            LOG_ERROR("node_a.client", std::string("stream failed: ") + ex.what());
        }

        if (!running_.load()) {
            break;
        }

        LOG_WARN("node_a.client",
                 "reconnecting after " + std::to_string(backoff_seconds) + " second(s)");
        std::this_thread::sleep_for(std::chrono::seconds(backoff_seconds));
        backoff_seconds = std::min(backoff_seconds * 2, 16);
    }
}

void AccelClient::stop() {
    running_.store(false);
    impl_->sensor_queue.shutdown();
}

void AccelClient::try_connect() {
    validate_tls_config_for_client(impl_->config.tls, "node_a.client");
    impl_->channel = grpc::CreateCustomChannel(impl_->config.server_address,
                                               make_channel_credentials(impl_->config.tls),
                                               make_channel_arguments(impl_->config.tls));
    impl_->stub = AccelerometerService::NewStub(impl_->channel);

    grpc::ClientContext context;
    auto stream = impl_->stub->StreamAccelData(&context);
    if (!stream) {
        throw std::runtime_error("failed to create client stream");
    }

    LOG_INFO("node_a.client", "connected to " + impl_->config.server_address);

    std::thread reader([this, &stream]() {
        AccelModule result_message;
        while (running_.load() && stream->Read(&result_message)) {
            if (result_message.version() != PROTOCOL_VERSION) {
                LOG_WARN("node_a.client", "received unexpected protocol version: " +
                                              result_message.version());
            }

            AccelResult result{result_message.timestamp(), result_message.module()};
            impl_->log_writer.write(result);
            LOG_INFO("node_a.client", "logged module for timestamp " +
                                          std::to_string(result.timestamp));
        }
    });

    while (running_.load()) {
        auto item = impl_->sensor_queue.pop_for(std::chrono::milliseconds(200));
        if (!item.has_value()) {
            if (impl_->sensor_queue.is_shutdown()) {
                break;
            }
            continue;
        }

        AccelPacket packet;
        packet.set_timestamp(item->timestamp);
        packet.set_x(item->x);
        packet.set_y(item->y);
        packet.set_z(item->z);
        packet.set_version(PROTOCOL_VERSION);
        packet.set_api_key(impl_->config.api_key);

        if (!stream->Write(packet)) {
            LOG_WARN("node_a.client", "server stopped accepting packets");
            break;
        }
    }

    stream->WritesDone();
    reader.join();

    const grpc::Status status = stream->Finish();
    if (!status.ok() && running_.load()) {
        LOG_ERROR("node_a.client",
                  "security/transport failure: code=" + std::to_string(status.error_code()) +
                  " message=" + status.error_message());
        throw std::runtime_error(status.error_message());
    }

    LOG_INFO("node_a.client", "stream finished");
}

}
