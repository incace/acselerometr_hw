#include "acselerometer/node_b/accel_service.hpp"

#include "acselerometer/common/grpc_tls.hpp"
#include "acselerometer/common/logger.hpp"
#include "acselerometer/common/types.hpp"

#include "accelerometer.grpc.pb.h"

#include <grpcpp/grpcpp.h>

#include <cmath>

namespace acselerometer {

namespace {

class NodeBGrpcService final : public AccelerometerService::Service {
public:
    grpc::Status StreamAccelData(grpc::ServerContext* context,
                                 grpc::ServerReaderWriter<AccelModule, AccelPacket>* stream) override {
        LOG_INFO("node_b", "secure stream opened from " +
                               describe_peer_identity(*context->auth_context()));
        AccelPacket packet;
        while (stream->Read(&packet)) {
            if (packet.version() != PROTOCOL_VERSION) {
                LOG_WARN("node_b", "unexpected packet version: " + packet.version());
            }

            AccelModule result;
            result.set_timestamp(packet.timestamp());
            result.set_module(std::sqrt(packet.x() * packet.x() +
                                        packet.y() * packet.y() +
                                        packet.z() * packet.z()));
            result.set_version(PROTOCOL_VERSION);

            if (!stream->Write(result)) {
                LOG_ERROR("node_b", "failed to write response to peer");
                return grpc::Status(grpc::StatusCode::UNAVAILABLE, "failed to write response");
            }
        }

        return grpc::Status::OK;
    }
};

}

struct AccelService::Impl {
    explicit Impl(const NodeBConfig& config_value) : config(config_value) {}

    NodeBConfig config;
    NodeBGrpcService service;
    std::unique_ptr<grpc::Server> server;
};

AccelService::AccelService(const NodeBConfig& config) : impl_(std::make_unique<Impl>(config)) {}

AccelService::~AccelService() = default;

void AccelService::start() {
    validate_tls_config_for_server(impl_->config.tls, "node_b.listener");
    grpc::ServerBuilder builder;
    builder.AddListeningPort(impl_->config.listen_address, make_server_credentials(impl_->config.tls));
    builder.RegisterService(&impl_->service);
    impl_->server = builder.BuildAndStart();

    if (!impl_->server) {
        throw std::runtime_error("failed to start node B server on " + impl_->config.listen_address);
    }

    LOG_INFO("node_b", "listening on " + impl_->config.listen_address);
}

void AccelService::wait() {
    if (impl_->server) {
        impl_->server->Wait();
    }
}

void AccelService::shutdown() {
    if (impl_->server) {
        impl_->server->Shutdown();
    }
}

}
