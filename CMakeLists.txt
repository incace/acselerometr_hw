cmake_minimum_required(VERSION 3.16)
project(acselerometer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Protobuf REQUIRED)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GRPC REQUIRED IMPORTED_TARGET grpc++)

find_program(GRPC_CPP_PLUGIN_EXECUTABLE grpc_cpp_plugin REQUIRED)

set(PROTO_FILE "${CMAKE_CURRENT_SOURCE_DIR}/proto/accelerometer.proto")
set(GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${GENERATED_DIR}")

add_custom_command(
    OUTPUT
        "${GENERATED_DIR}/accelerometer.pb.cc"
        "${GENERATED_DIR}/accelerometer.pb.h"
        "${GENERATED_DIR}/accelerometer.grpc.pb.cc"
        "${GENERATED_DIR}/accelerometer.grpc.pb.h"
    COMMAND protobuf::protoc
    ARGS
        --proto_path "${CMAKE_CURRENT_SOURCE_DIR}/proto"
        --cpp_out "${GENERATED_DIR}"
        --grpc_out "${GENERATED_DIR}"
        --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN_EXECUTABLE}
        "${PROTO_FILE}"
    DEPENDS "${PROTO_FILE}"
    VERBATIM
)

add_library(acselerometer_proto
    "${GENERATED_DIR}/accelerometer.pb.cc"
    "${GENERATED_DIR}/accelerometer.grpc.pb.cc"
)
target_include_directories(acselerometer_proto PUBLIC "${GENERATED_DIR}")
target_link_libraries(acselerometer_proto PUBLIC PkgConfig::GRPC protobuf::libprotobuf)

add_library(acselerometer_core
    src/common/config.cpp
    src/common/grpc_tls.cpp
    src/common/logger.cpp
    src/node_a/sensor_source.cpp
    src/node_a/log_writer.cpp
    src/node_a/accel_client.cpp
    src/node_b/accel_service.cpp
    src/server/duplicate_filter.cpp
    src/server/accel_server.cpp
)
target_include_directories(acselerometer_core
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${GENERATED_DIR}"
)
target_link_libraries(acselerometer_core
    PUBLIC
        acselerometer_proto
        Threads::Threads
)

add_executable(accelerometer_node_a apps/node_a_main.cpp)
target_link_libraries(accelerometer_node_a PRIVATE acselerometer_core)

add_executable(accelerometer_server apps/server_main.cpp)
target_link_libraries(accelerometer_server PRIVATE acselerometer_core)

add_executable(accelerometer_node_b apps/node_b_main.cpp)
target_link_libraries(accelerometer_node_b PRIVATE acselerometer_core)

add_executable(duplicate_filter_test tests/duplicate_filter_test.cpp)
target_link_libraries(duplicate_filter_test PRIVATE acselerometer_core)

enable_testing()
add_test(NAME duplicate_filter_test COMMAND duplicate_filter_test)
