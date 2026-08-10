#pragma once
#include <string>
#include <memory>
#include <grpcpp/grpcpp.h>
#include "kv.grpc.pb.h"

class KVClient {
public:
    KVClient(const std::string& address);
    std::string get(const std::string& key);
    bool put(const std::string& key, const std::string& value);
    bool del(const std::string& key);
    std::string getClusterInfo();

private:
    std::unique_ptr<kvstore::KVStore::Stub> stub_;
};
