#pragma once
#include <string>
#include <map>
#include <vector>
#include <functional>
#include <optional>

class ConsistentHashRing {
public:
    explicit ConsistentHashRing(int virtualNodes = 150);

    // Add a node to the ring
    void addNode(const std::string& nodeId);

    // Remove a node from the ring
    void removeNode(const std::string& nodeId);

    // Get the node responsible for a given key
    std::optional<std::string> getNode(const std::string& key) const;

    // Get all nodes in the ring
    std::vector<std::string> getNodes() const;

    // Get number of virtual nodes per physical node
    int getVirtualNodes() const { return virtualNodes_; }

    // Get total slots in ring
    size_t getRingSize() const { return ring_.size(); }

    // Print ring state (for debugging)
    void printRing() const;

private:
    size_t hash(const std::string& key) const;

    int virtualNodes_;
    std::map<size_t, std::string> ring_;
    std::vector<std::string> nodes_;
    std::hash<std::string> hasher_;
};