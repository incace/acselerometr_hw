#include "acselerometer/common/grpc_tls.hpp"

#include "acselerometer/common/logger.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace acselerometer {

namespace {

std::string read_file(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to open file: " + path);
    }

    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

void require_non_empty(const std::string& value,
                       const std::string& field_name,
                       const std::string& component) {
    if (value.empty()) {
        throw std::runtime_error(component + ": missing TLS field " + field_name);
    }
}

}

void validate_tls_config_for_client(const TlsConfig& tls, const std::string& component) {
    if (!tls.enabled) {
        return;
    }

    require_non_empty(tls.ca_cert_path, "ca_cert_path", component);
    require_non_empty(tls.cert_path, "cert_path", component);
    require_non_empty(tls.key_path, "key_path", component);
}

void validate_tls_config_for_server(const TlsConfig& tls, const std::string& component) {
    if (!tls.enabled) {
        return;
    }

    require_non_empty(tls.ca_cert_path, "ca_cert_path", component);
    require_non_empty(tls.cert_path, "cert_path", component);
    require_non_empty(tls.key_path, "key_path", component);
}

std::shared_ptr<grpc::ChannelCredentials> make_channel_credentials(const TlsConfig& tls) {
    if (!tls.enabled) {
        return grpc::InsecureChannelCredentials();
    }

    grpc::SslCredentialsOptions options;
    options.pem_root_certs = read_file(tls.ca_cert_path);
    options.pem_cert_chain = read_file(tls.cert_path);
    options.pem_private_key = read_file(tls.key_path);
    return grpc::SslCredentials(options);
}

std::shared_ptr<grpc::ServerCredentials> make_server_credentials(const TlsConfig& tls) {
    if (!tls.enabled) {
        return grpc::InsecureServerCredentials();
    }

    grpc::SslServerCredentialsOptions::PemKeyCertPair pair;
    pair.private_key = read_file(tls.key_path);
    pair.cert_chain = read_file(tls.cert_path);

    grpc::SslServerCredentialsOptions options;
    options.pem_root_certs = read_file(tls.ca_cert_path);
    options.pem_key_cert_pairs.push_back(pair);
    options.client_certificate_request =
        GRPC_SSL_REQUEST_AND_REQUIRE_CLIENT_CERTIFICATE_AND_VERIFY;
    return grpc::SslServerCredentials(options);
}

grpc::ChannelArguments make_channel_arguments(const TlsConfig& tls) {
    grpc::ChannelArguments args;
    if (tls.enabled && !tls.target_name_override.empty()) {
        args.SetSslTargetNameOverride(tls.target_name_override);
    }
    return args;
}

std::string describe_peer_identity(const grpc::AuthContext& auth_context) {
    for (const auto& property_name : auth_context.GetPeerIdentity()) {
        return std::string(property_name.data(), property_name.length());
    }
    return "unknown-peer";
}

}
