cmake_minimum_required(VERSION 3.15)
project(DistributedKVStore)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(kvstore
    src/main.cpp
    src/storage/storage_engine.cpp
    src/hashing/consistent_hash.cpp
    src/raft/raft_node.cpp
)

target_include_directories(kvstore PRIVATE src)
