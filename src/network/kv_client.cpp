#include "kv_client.h"
#include <iostream>

KVClient::KVClient(const std::string& address) {
    auto channel = grpc::CreateChannel(address, grpc::InsecureChannelCredentials());
    stub_ = kvstore::KVStore::NewStub(channel);
}

std::string KVClient::get(const std::string& key) {
    kvstore::GetRequest request;
    request.set_key(key);
    kvstore::GetResponse response;
    grpc::ClientContext context;
    grpc::Status status = stub_->Get(&context, request, &response);
    if (status.ok() && response.found()) return response.value();
    return "";
}

bool KVClient::put(const std::string& key, const std::string& value) {
    kvstore::PutRequest request;
    request.set_key(key);
    request.set_value(value);
    kvstore::PutResponse response;
    grpc::ClientContext context;
    grpc::Status status = stub_->Put(&context, request, &response);
    return status.ok() && response.success();
}

bool KVClient::del(const std::string& key) {
    kvstore::DeleteRequest request;
    request.set_key(key);
    kvstore::DeleteResponse response;
    grpc::ClientContext context;
    grpc::Status status = stub_->Delete(&context, request, &response);
    return status.ok() && response.success();
}

std::string KVClient::getClusterInfo() {
    kvstore::ClusterInfoRequest request;
    kvstore::ClusterInfoResponse response;
    grpc::ClientContext context;
    grpc::Status status = stub_->GetClusterInfo(&context, request, &response);
    if (!status.ok()) return "Error getting cluster info";
    return "Node: " + response.node_id() +
           " | Leader: " + response.leader_id() +
           " | Term: " + std::to_string(response.current_term()) +
           " | Keys: " + std::to_string(response.total_keys());
}
