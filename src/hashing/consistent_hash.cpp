#include "consistent_hash.h"
#include <iostream>
#include <algorithm>

ConsistentHashRing::ConsistentHashRing(int virtualNodes)
    : virtualNodes_(virtualNodes) {}

size_t ConsistentHashRing::hash(const std::string& key) const {
    return hasher_(key);
}

void ConsistentHashRing::addNode(const std::string& nodeId) {
    // Check if node already exists
    if (std::find(nodes_.begin(), nodes_.end(), nodeId) != nodes_.end()) {
        return;
    }

    nodes_.push_back(nodeId);

    // Add virtual nodes to the ring
    for (int i = 0; i < virtualNodes_; i++) {
        std::string virtualKey = nodeId + "#" + std::to_string(i);
        size_t hashValue = hash(virtualKey);
        ring_[hashValue] = nodeId;
    }

    std::cout << "[Ring] Added node: " << nodeId
              << " (" << virtualNodes_ << " virtual nodes)\n";
}

void ConsistentHashRing::removeNode(const std::string& nodeId) {
    auto it = std::find(nodes_.begin(), nodes_.end(), nodeId);
    if (it == nodes_.end()) {
        std::cout << "[Ring] Node not found: " << nodeId << "\n";
        return;
    }

    nodes_.erase(it);

    // Remove all virtual nodes for this physical node
    auto ringIt = ring_.begin();
    while (ringIt != ring_.end()) {
        if (ringIt->second == nodeId) {
            ringIt = ring_.erase(ringIt);
        } else {
            ++ringIt;
        }
    }

    std::cout << "[Ring] Removed node: " << nodeId << "\n";
}

std::optional<std::string> ConsistentHashRing::getNode(const std::string& key) const {
    if (ring_.empty()) {
        return std::nullopt;
    }

    size_t hashValue = hash(key);

    // Find the first node clockwise from the hash
    auto it = ring_.lower_bound(hashValue);

    // Wrap around to the beginning if we're past the end
    if (it == ring_.end()) {
        it = ring_.begin();
    }

    return it->second;
}

std::vector<std::string> ConsistentHashRing::getNodes() const {
    return nodes_;
}

void ConsistentHashRing::printRing() const {
    std::cout << "\n[Ring] Current state (" << nodes_.size()
              << " nodes, " << ring_.size() << " slots):\n";
    for (const auto& node : nodes_) {
        int count = 0;
        for (const auto& [hash, id] : ring_) {
            if (id == node) count++;
        }
        std::cout << "  " << node << ": " << count << " virtual nodes\n";
    }
    std::cout << "\n";
}