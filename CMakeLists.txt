cmake_minimum_required(VERSION 3.15)
project(DistributedKVStore)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(Protobuf REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GRPC REQUIRED grpc++)

add_executable(kvstore
    src/main.cpp
    src/storage/storage_engine.cpp
    src/hashing/consistent_hash.cpp
    src/raft/raft_node.cpp
    src/network/kv.pb.cc
    src/network/kv.grpc.pb.cc
    src/network/kv_server.cpp
    src/network/kv_client.cpp
)

target_include_directories(kvstore PRIVATE src src/network ${GRPC_INCLUDE_DIRS})
target_link_libraries(kvstore
    protobuf
    ${GRPC_LIBRARIES}
    gpr
    pthread
    absl_synchronization
    absl_status
    absl_strings
    absl_base
)
