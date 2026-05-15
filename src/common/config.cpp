#include "acselerometer/common/config.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace acselerometer {

namespace {

std::string trim(std::string value) {
    auto not_space = [](unsigned char ch) { return !std::isspace(ch); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
    return value;
}

}

std::unordered_map<std::string, std::string> ConfigLoader::parse_file(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw ParseError("failed to open config file: " + path);
    }

    std::unordered_map<std::string, std::string> values;
    std::string line;
    std::size_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        const auto comment_pos = line.find('#');
        if (comment_pos != std::string::npos) {
            line.erase(comment_pos);
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        const auto separator_pos = line.find('=');
        if (separator_pos == std::string::npos) {
            throw ParseError("invalid config line " + std::to_string(line_number) + " in " + path);
        }

        auto key = trim(line.substr(0, separator_pos));
        auto value = trim(line.substr(separator_pos + 1));
        if (key.empty()) {
            throw ParseError("empty config key on line " + std::to_string(line_number) + " in " + path);
        }

        values[std::move(key)] = std::move(value);
    }

    return values;
}

bool ConfigLoader::get_bool(const std::unordered_map<std::string, std::string>& m,
                            const std::string& key,
                            bool def) {
    const auto it = m.find(key);
    if (it == m.end()) {
        return def;
    }

    std::string value = it->second;
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });

    if (value == "1" || value == "true" || value == "yes" || value == "on") {
        return true;
    }
    if (value == "0" || value == "false" || value == "no" || value == "off") {
        return false;
    }

    throw ParseError("invalid bool value for key: " + key);
}

int ConfigLoader::get_int(const std::unordered_map<std::string, std::string>& m,
                          const std::string& key,
                          int def) {
    const auto it = m.find(key);
    if (it == m.end()) {
        return def;
    }

    try {
        return std::stoi(it->second);
    } catch (const std::exception&) {
        throw ParseError("invalid int value for key: " + key);
    }
}

float ConfigLoader::get_float(const std::unordered_map<std::string, std::string>& m,
                              const std::string& key,
                              float def) {
    const auto it = m.find(key);
    if (it == m.end()) {
        return def;
    }

    try {
        return std::stof(it->second);
    } catch (const std::exception&) {
        throw ParseError("invalid float value for key: " + key);
    }
}

std::string ConfigLoader::get_str(const std::unordered_map<std::string, std::string>& m,
                                  const std::string& key,
                                  const std::string& def) {
    const auto it = m.find(key);
    return it == m.end() ? def : it->second;
}

NodeAConfig ConfigLoader::load_node_a(const std::string& path) {
    const auto values = parse_file(path);

    NodeAConfig config;
    config.server_address = get_str(values, "server_address", config.server_address);
    config.log_file = get_str(values, "log_file", config.log_file);
    config.sensor_frequency_hz = get_int(values, "sensor_frequency_hz", config.sensor_frequency_hz);
    config.api_key = get_str(values, "api_key", config.api_key);
    config.tls.enabled = get_bool(values, "tls_enabled", config.tls.enabled);
    config.tls.ca_cert_path = get_str(values, "ca_cert_path", config.tls.ca_cert_path);
    config.tls.cert_path = get_str(values, "cert_path", config.tls.cert_path);
    config.tls.key_path = get_str(values, "key_path", config.tls.key_path);
    config.tls.target_name_override =
        get_str(values, "target_name_override", config.tls.target_name_override);
    return config;
}

ServerConfig ConfigLoader::load_server(const std::string& path) {
    const auto values = parse_file(path);

    ServerConfig config;
    config.listen_address = get_str(values, "listen_address", config.listen_address);
    config.node_b_address = get_str(values, "node_b_address", config.node_b_address);
    config.duplicate_threshold = get_float(values, "duplicate_threshold", config.duplicate_threshold);
    config.api_key = get_str(values, "api_key", config.api_key);
    config.tls.enabled = get_bool(values, "tls_enabled", config.tls.enabled);
    config.tls.ca_cert_path = get_str(values, "ca_cert_path", config.tls.ca_cert_path);
    config.tls.cert_path = get_str(values, "cert_path", config.tls.cert_path);
    config.tls.key_path = get_str(values, "key_path", config.tls.key_path);
    config.tls.target_name_override =
        get_str(values, "target_name_override", config.tls.target_name_override);
    return config;
}

NodeBConfig ConfigLoader::load_node_b(const std::string& path) {
    const auto values = parse_file(path);

    NodeBConfig config;
    config.listen_address = get_str(values, "listen_address", config.listen_address);
    config.tls.enabled = get_bool(values, "tls_enabled", config.tls.enabled);
    config.tls.ca_cert_path = get_str(values, "ca_cert_path", config.tls.ca_cert_path);
    config.tls.cert_path = get_str(values, "cert_path", config.tls.cert_path);
    config.tls.key_path = get_str(values, "key_path", config.tls.key_path);
    config.tls.target_name_override =
        get_str(values, "target_name_override", config.tls.target_name_override);
    return config;
}

}
