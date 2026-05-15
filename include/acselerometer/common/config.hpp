#pragma once

#include <unordered_map>
#include <string>
#include <stdexcept>

namespace acselerometer {

struct TlsConfig {
    bool        enabled{false};
    std::string ca_cert_path;
    std::string cert_path;
    std::string key_path;
    std::string target_name_override;
};

struct NodeAConfig {
    std::string server_address{"localhost:50051"};
    std::string log_file{"accel_module.log"};
    int         sensor_frequency_hz{50};
    std::string api_key;
    TlsConfig   tls;
};

struct ServerConfig {
    std::string listen_address{"0.0.0.0:50051"};
    std::string node_b_address{"localhost:50052"};
    float       duplicate_threshold{0.00005f};
    std::string api_key;
    TlsConfig   tls;
};

struct NodeBConfig {
    std::string listen_address{"0.0.0.0:50052"};
    TlsConfig   tls;
};

class ConfigLoader {
public:
    static NodeAConfig   load_node_a(const std::string& path);
    static ServerConfig  load_server(const std::string& path);
    static NodeBConfig   load_node_b(const std::string& path);

    struct ParseError : std::runtime_error {
        using std::runtime_error::runtime_error;
    };

private:

    static std::unordered_map<std::string, std::string> parse_file(const std::string& path);
    static bool   get_bool  (const std::unordered_map<std::string,std::string>& m, const std::string& k, bool   def);
    static int    get_int   (const std::unordered_map<std::string,std::string>& m, const std::string& k, int    def);
    static float  get_float (const std::unordered_map<std::string,std::string>& m, const std::string& k, float  def);
    static std::string get_str(const std::unordered_map<std::string,std::string>& m, const std::string& k, const std::string& def);
};

}
