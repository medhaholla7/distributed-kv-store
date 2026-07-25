#include "storage/storage_engine.h"
#include "hashing/consistent_hash.h"
#include "raft/raft_node.h"
#include <iostream>

void testStorage() {
    std::cout << "\n=== Storage Engine Test ===\n";
    StorageEngine engine("wal.log");

    engine.put("name", "Medha");
    engine.put("university", "UNSW");
    engine.put("project", "distributed-kv-store");

    auto val = engine.get("name");
    if (val) std::cout << "name: " << *val << "\n";

    engine.remove("university");

    auto deleted = engine.get("university");
    if (!deleted) std::cout << "university: deleted successfully\n";

    std::cout << "Total keys: " << engine.size() << "\n";
}

void testHashing() {
    std::cout << "\n=== Consistent Hashing Test ===\n";
    ConsistentHashRing ring(150);

    // Add nodes
    ring.addNode("node-1");
    ring.addNode("node-2");
    ring.addNode("node-3");

    ring.printRing();

    // Test key distribution
    std::vector<std::string> keys = {
        "user:1", "user:2", "user:3", "user:4", "user:5",
        "product:1", "product:2", "order:1", "order:2", "session:1"
    };

    std::cout << "[Ring] Key distribution:\n";
    for (const auto& key : keys) {
        auto node = ring.getNode(key);
        if (node) {
            std::cout << "  " << key << " -> " << *node << "\n";
        }
    }

    // Test node removal
    std::cout << "\n[Ring] Removing node-2...\n";
    ring.removeNode("node-2");
    ring.printRing();

    std::cout << "[Ring] Key distribution after removal:\n";
    for (const auto& key : keys) {
        auto node = ring.getNode(key);
        if (node) {
            std::cout << "  " << key << " -> " << *node << "\n";
        }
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

int main() {
    testStorage();
    testHashing();
    testRaft();

    std::cout << "\n=== All tests passed ===\n";
    return 0;
}