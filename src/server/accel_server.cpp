#include "acselerometer/server/accel_server.hpp"

#include "acselerometer/common/grpc_tls.hpp"
#include "acselerometer/common/logger.hpp"

#include "accelerometer.grpc.pb.h"

#include <grpcpp/grpcpp.h>

#include <memory>
#include <optional>
#include <thread>

namespace acselerometer {

namespace {

class RelayService final : public AccelerometerService::Service {
public:
    explicit RelayService(const ServerConfig& config)
        : config_(config) {}

    grpc::Status StreamAccelData(grpc::ServerContext* context_a,
                                 grpc::ServerReaderWriter<AccelModule, AccelPacket>* stream_a) override {
        const auto peer = describe_peer_identity(*context_a->auth_context());
        LOG_INFO("server", "node A stream opened from " + peer);
        DuplicateFilter duplicate_filter(config_.duplicate_threshold);

        std::optional<grpc::ClientContext> context_b;
        std::unique_ptr<grpc::ClientReaderWriter<AccelPacket, AccelModule>> stream_b;
        std::optional<std::thread> relay_thread;

        auto connect_node_b = [&]() {
            validate_tls_config_for_client(config_.tls, "server.client_to_b");
            auto channel = grpc::CreateCustomChannel(config_.node_b_address,
                                                     make_channel_credentials(config_.tls),
                                                     make_channel_arguments(config_.tls));
            auto stub = AccelerometerService::NewStub(channel);
            context_b.emplace();
            stream_b = stub->StreamAccelData(&*context_b);
            if (!stream_b) {
                throw std::runtime_error("failed to connect to node B");
            }

            relay_thread.emplace([&]() {
                AccelModule module;
                while (stream_b->Read(&module)) {
                    if (!stream_a->Write(module)) {
                        LOG_WARN("server", "failed to forward module to node A");
                        break;
                    }
                }
            });
        };

        AccelPacket packet;
        bool authenticated = false;
        while (stream_a->Read(&packet)) {
            if (packet.version() != PROTOCOL_VERSION) {
                LOG_WARN("server", "unexpected packet version: " + packet.version());
            }

            if (!authenticated) {
                if (!config_.api_key.empty() && packet.api_key() != config_.api_key) {
                    LOG_ERROR("server", "application authentication failed for " + peer);
                    return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "invalid api key");
                }
                authenticated = true;
                LOG_INFO("server", "application authentication passed for " + peer);
                try {
                    connect_node_b();
                } catch (const std::exception& ex) {
                    LOG_ERROR("server", std::string("failed to establish secure channel to node B: ") +
                                            ex.what());
                    return grpc::Status(grpc::StatusCode::UNAVAILABLE, ex.what());
                }
            }

            AccelData data{packet.timestamp(), packet.x(), packet.y(), packet.z()};
            if (duplicate_filter.is_duplicate(data)) {
                LOG_DEBUG("server", "duplicate packet dropped");
                continue;
            }

            if (!stream_b || !stream_b->Write(packet)) {
                if (context_b) {
                    context_b->TryCancel();
                }
                if (relay_thread && relay_thread->joinable()) {
                    relay_thread->join();
                }
                const grpc::Status status = stream_b ? stream_b->Finish() : grpc::Status::OK;
                return status.ok()
                    ? grpc::Status(grpc::StatusCode::UNAVAILABLE, "node B write failed")
                    : status;
            }
        }

        grpc::Status status_b = grpc::Status::OK;
        if (stream_b) {
            stream_b->WritesDone();
            if (relay_thread && relay_thread->joinable()) {
                relay_thread->join();
            }
            status_b = stream_b->Finish();
        }
        LOG_INFO("server", "node A stream closed for " + peer);

        if (!status_b.ok()) {
            LOG_ERROR("server",
                      "secure relay to node B failed: code=" + std::to_string(status_b.error_code()) +
                      " message=" + status_b.error_message());
            return status_b;
        }
        return grpc::Status::OK;
    }

private:
    ServerConfig config_;
};

}

struct AccelServer::Impl {
    explicit Impl(const ServerConfig& config_value)
        : config(config_value),
          service(config_value) {}

    ServerConfig config;
    RelayService service;
    std::unique_ptr<grpc::Server> server;
};

AccelServer::AccelServer(const ServerConfig& config) : impl_(std::make_unique<Impl>(config)) {}

AccelServer::~AccelServer() = default;

void AccelServer::start() {
    validate_tls_config_for_server(impl_->config.tls, "server.listener");
    grpc::ServerBuilder builder;
    builder.AddListeningPort(impl_->config.listen_address, make_server_credentials(impl_->config.tls));
    builder.RegisterService(&impl_->service);
    impl_->server = builder.BuildAndStart();

    if (!impl_->server) {
        throw std::runtime_error("failed to start server on " + impl_->config.listen_address);
    }

    LOG_INFO("server", "listening on " + impl_->config.listen_address);
}

void AccelServer::wait() {
    if (impl_->server) {
        impl_->server->Wait();
    }
}

void AccelServer::shutdown() {
    if (impl_->server) {
        impl_->server->Shutdown();
    }
}

}
