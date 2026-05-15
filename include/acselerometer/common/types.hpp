#pragma once

#include <cstdint>
#include <string>

namespace acselerometer {

inline constexpr const char* PROTOCOL_VERSION   = "1.0";
inline constexpr const char* API_KEY_METADATA   = "x-api-key";
inline constexpr int         DEFAULT_SENSOR_HZ  = 50;

struct AccelData {
    int64_t timestamp{0};
    float   x{0.0f};
    float   y{0.0f};
    float   z{0.0f};
};

struct AccelResult {
    int64_t timestamp{0};
    float   module{0.0f};
};

}
