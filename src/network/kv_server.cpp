#include "kv_server.h"
#include <iostream>

grpc::Status KVStoreServiceImpl::Get(grpc::ServerContext* context,
                                      const kvstore::GetRequest* request,
                                      kvstore::GetResponse* response) {
    auto value = storage_->get(request->key());
    if (value) {
        response->set_value(*value);
        response->set_found(true);
    } else {
        response->set_found(false);
        response->set_error("Key not found");
    }
    return grpc::Status::OK;
}

grpc::Status KVStoreServiceImpl::Put(grpc::ServerContext* context,
                                      const kvstore::PutRequest* request,
                                      kvstore::PutResponse* response) {
    if (!raft_->isLeader()) {
        response->set_success(false);
        response->set_error("Not leader");
        response->set_leader_hint(raft_->getLeaderId());
        return grpc::Status::OK;
    }
    storage_->put(request->key(), request->value());
    response->set_success(true);
    return grpc::Status::OK;
}

grpc::Status KVStoreServiceImpl::Delete(grpc::ServerContext* context,
                                         const kvstore::DeleteRequest* request,
                                         kvstore::DeleteResponse* response) {
    if (!raft_->isLeader()) {
        response->set_success(false);
        response->set_error("Not leader");
        return grpc::Status::OK;
    }
    storage_->remove(request->key());
    response->set_success(true);
    return grpc::Status::OK;
}

grpc::Status KVStoreServiceImpl::GetClusterInfo(grpc::ServerContext* context,
                                                  const kvstore::ClusterInfoRequest* request,
                                                  kvstore::ClusterInfoResponse* response) {
    response->set_node_id(nodeId_);
    response->set_leader_id(raft_->getLeaderId());
    response->set_current_term(raft_->getCurrentTerm());
    response->set_total_keys(storage_->size());
    for (const auto& node : ring_->getNodes()) {
        response->add_peers(node);
    }
    return grpc::Status::OK;
}

KVServer::KVServer(const std::string& nodeId,
                   const std::string& address,
                   StorageEngine* storage,
                   ConsistentHashRing* ring,
                   RaftNode* raft)
    : nodeId_(nodeId), address_(address), storage_(storage), ring_(ring), raft_(raft) {}

void KVServer::start() {
    KVStoreServiceImpl service(nodeId_, storage_, ring_, raft_);
    grpc::ServerBuilder builder;
    builder.AddListeningPort(address_, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);
    server_ = builder.BuildAndStart();
    running_ = true;
    std::cout << "[" << nodeId_ << "] gRPC server listening on " << address_ << "\n";
    server_->Wait();
}

void KVServer::stop() {
    if (server_) {
        server_->Shutdown();
        running_ = false;
        std::cout << "[" << nodeId_ << "] gRPC server stopped\n";
    }
}
