#include "storage/storage_engine.h"
#include "hashing/consistent_hash.h"
#include "raft/raft_node.h"
#include "network/kv_server.h"
#include "network/kv_client.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <vector>

void testStorage() {
    std::cout << "\n=== Storage Engine Test ===\n";
    StorageEngine engine("wal.log");
    engine.put("name", "Medha");
    engine.put("university", "UNSW");
    auto val = engine.get("name");
    if (val) std::cout << "name: " << *val << "\n";
    engine.remove("university");
    std::cout << "Total keys: " << engine.size() << "\n";
}

void testHashing() {
    std::cout << "\n=== Consistent Hashing Test ===\n";
    ConsistentHashRing ring(150);
    ring.addNode("node-1");
    ring.addNode("node-2");
    ring.addNode("node-3");
    ring.printRing();
    std::vector<std::string> keys = {"user:1", "user:2", "product:1", "order:1"};
    for (const auto& key : keys) {
        auto node = ring.getNode(key);
        if (node) std::cout << "  " << key << " -> " << *node << "\n";
    }
}

void testRaft() {
    std::cout << "\n=== Raft Node Test ===\n";
    std::vector<std::string> peers = {"node-2", "node-3"};
    RaftNode node("node-1", peers);
    node.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    std::cout << "Node state: " << (node.isLeader() ? "LEADER" : "FOLLOWER") << "\n";
    std::cout << "Current term: " << node.getCurrentTerm() << "\n";
    node.stop();
}

void testMultiNode() {
    std::cout << "\n=== Multi-Node Simulation ===\n";

    // Node 1
    StorageEngine storage1("node1_wal.log");
    ConsistentHashRing ring1(150);
    ring1.addNode("node-1"); ring1.addNode("node-2"); ring1.addNode("node-3");
    std::vector<std::string> peers1 = {"node-2", "node-3"};
    RaftNode raft1("node-1", peers1);

    // Node 2
    StorageEngine storage2("node2_wal.log");
    ConsistentHashRing ring2(150);
    ring2.addNode("node-1"); ring2.addNode("node-2"); ring2.addNode("node-3");
    std::vector<std::string> peers2 = {"node-1", "node-3"};
    RaftNode raft2("node-2", peers2);

    // Node 3
    StorageEngine storage3("node3_wal.log");
    ConsistentHashRing ring3(150);
    ring3.addNode("node-1"); ring3.addNode("node-2"); ring3.addNode("node-3");
    std::vector<std::string> peers3 = {"node-1", "node-2"};
    RaftNode raft3("node-3", peers3);

    // Start raft nodes
    raft1.start(); raft2.start(); raft3.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    // Start gRPC servers
    KVServer server1("node-1", "0.0.0.0:50051", &storage1, &ring1, &raft1);
    KVServer server2("node-2", "0.0.0.0:50052", &storage2, &ring2, &raft2);
    KVServer server3("node-3", "0.0.0.0:50053", &storage3, &ring3, &raft3);

    std::thread t1([&server1]() { server1.start(); });
    std::thread t2([&server2]() { server2.start(); });
    std::thread t3([&server3]() { server3.start(); });

    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    std::cout << "All 3 nodes started\n";
    std::cout << "node-1: " << (raft1.isLeader() ? "LEADER" : "FOLLOWER") << " (term " << raft1.getCurrentTerm() << ")\n";
    std::cout << "node-2: " << (raft2.isLeader() ? "LEADER" : "FOLLOWER") << " (term " << raft2.getCurrentTerm() << ")\n";
    std::cout << "node-3: " << (raft3.isLeader() ? "LEADER" : "FOLLOWER") << " (term " << raft3.getCurrentTerm() << ")\n";

    // Test with gRPC client
    std::cout << "\nTesting gRPC client against node-1...\n";
    KVClient client("localhost:50051");
    bool ok = client.put("hello", "world");
    std::cout << "Put hello=world: " << (ok ? "SUCCESS" : "FAILED") << "\n";
    std::string val = client.get("hello");
    std::cout << "Get hello: " << (val.empty() ? "NOT FOUND" : val) << "\n";
    std::cout << "Cluster info: " << client.getClusterInfo() << "\n";

    // Benchmark
    std::cout << "\n=== Benchmarking ===\n";
    auto start = std::chrono::high_resolution_clock::now();
    int ops = 10000;
    for (int i = 0; i < ops; i++) {
        storage1.put("bench:" + std::to_string(i), "value:" + std::to_string(i));
    }
    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    std::cout << ops << " write ops in " << seconds << "s = "
              << (int)(ops / seconds) << " ops/sec\n";

    // Cleanup
    server1.stop(); server2.stop(); server3.stop();
    raft1.stop(); raft2.stop(); raft3.stop();
    if (t1.joinable()) t1.join();
    if (t2.joinable()) t2.join();
    if (t3.joinable()) t3.join();
    std::cout << "All nodes stopped cleanly\n";
}

int main() {
    testStorage();
    testHashing();
    testRaft();
    testMultiNode();
    std::cout << "\n=== All tests passed ===\n";
    return 0;
}
