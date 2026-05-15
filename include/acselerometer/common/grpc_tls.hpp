#pragma once

#include "acselerometer/common/config.hpp"

#include <grpcpp/channel.h>
#include <grpcpp/security/credentials.h>
#include <grpcpp/security/server_credentials.h>
#include <grpcpp/support/channel_arguments.h>

#include <memory>
#include <string>

namespace acselerometer {

std::shared_ptr<grpc::ChannelCredentials> make_channel_credentials(const TlsConfig& tls);
std::shared_ptr<grpc::ServerCredentials> make_server_credentials(const TlsConfig& tls);
grpc::ChannelArguments make_channel_arguments(const TlsConfig& tls);
std::string describe_peer_identity(const grpc::AuthContext& auth_context);
void validate_tls_config_for_client(const TlsConfig& tls, const std::string& component);
void validate_tls_config_for_server(const TlsConfig& tls, const std::string& component);

}
