#pragma once
#include <string>
#include <memory>
#include <grpcpp/grpcpp.h>
#include "kv.grpc.pb.h"
#include "../storage/storage_engine.h"
#include "../hashing/consistent_hash.h"
#include "../raft/raft_node.h"

class KVStoreServiceImpl final : public kvstore::KVStore::Service {
public:
    KVStoreServiceImpl(const std::string& nodeId,
                       StorageEngine* storage,
                       ConsistentHashRing* ring,
                       RaftNode* raft)
        : nodeId_(nodeId), storage_(storage), ring_(ring), raft_(raft) {}

    grpc::Status Get(grpc::ServerContext* context,
                     const kvstore::GetRequest* request,
                     kvstore::GetResponse* response) override;

    grpc::Status Put(grpc::ServerContext* context,
                     const kvstore::PutRequest* request,
                     kvstore::PutResponse* response) override;

    grpc::Status Delete(grpc::ServerContext* context,
                        const kvstore::DeleteRequest* request,
                        kvstore::DeleteResponse* response) override;

    grpc::Status GetClusterInfo(grpc::ServerContext* context,
                                const kvstore::ClusterInfoRequest* request,
                                kvstore::ClusterInfoResponse* response) override;

private:
    std::string nodeId_;
    StorageEngine* storage_;
    ConsistentHashRing* ring_;
    RaftNode* raft_;
};

class KVServer {
public:
    KVServer(const std::string& nodeId,
             const std::string& address,
             StorageEngine* storage,
             ConsistentHashRing* ring,
             RaftNode* raft);

    void start();
    void stop();
    bool isRunning() const { return running_; }

private:
    std::string nodeId_;
    std::string address_;
    StorageEngine* storage_;
    ConsistentHashRing* ring_;
    RaftNode* raft_;
    std::unique_ptr<grpc::Server> server_;
    bool running_ = false;
};
