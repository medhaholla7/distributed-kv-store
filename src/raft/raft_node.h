#pragma once
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <functional>
#include <chrono>
#include <random>

// A single entry in the Raft log
struct LogEntry {
    int term;
    std::string command; // "PUT key value" or "DELETE key"
};

// The three states a Raft node can be in
enum class NodeState {
    FOLLOWER,
    CANDIDATE,
    LEADER
};

class RaftNode {
public:
    RaftNode(const std::string& nodeId, const std::vector<std::string>& peers);
    ~RaftNode();

    // Start the node
    void start();

    // Stop the node
    void stop();

    // Request a vote from this node (called by candidates)
    bool requestVote(int term, const std::string& candidateId, 
                     int lastLogIndex, int lastLogTerm);

    // Append entries (heartbeat if empty, replication if not)
    bool appendEntries(int term, const std::string& leaderId,
                       int prevLogIndex, int prevLogTerm,
                       const std::vector<LogEntry>& entries,
                       int leaderCommit);

    // Submit a command to the cluster (only works on leader)
    bool submit(const std::string& command);

    // Getters
    std::string getId() const { return nodeId_; }
    NodeState getState() const { return state_; }
    int getCurrentTerm() const { return currentTerm_; }
    std::string getLeaderId() const { return leaderId_; }
    bool isLeader() const { return state_ == NodeState::LEADER; }

    // Callback when an entry is committed
    std::function<void(const std::string&)> onCommit;

private:
    // Core Raft logic
    void electionLoop();
    void startElection();
    void becomeLeader();
    void becomeFollower(int term);
    void sendHeartbeats();
    void resetElectionTimer();
    bool isLogUpToDate(int lastLogIndex, int lastLogTerm);

    // Node identity
    std::string nodeId_;
    std::vector<std::string> peers_;

    // Persistent state (in real Raft, saved to disk)
    std::atomic<int> currentTerm_{0};
    std::string votedFor_;
    std::vector<LogEntry> log_;

    // Volatile state
    std::atomic<int> commitIndex_{0};
    std::atomic<int> lastApplied_{0};

    // Leader state
    std::map<std::string, int> nextIndex_;
    std::map<std::string, int> matchIndex_;

    // Node state
    std::atomic<NodeState> state_{NodeState::FOLLOWER};
    std::string leaderId_;

    // Timing
    std::chrono::steady_clock::time_point lastHeartbeat_;
    int electionTimeoutMs_;

    // Threading
    std::thread electionThread_;
    std::atomic<bool> running_{false};
    std::mutex mutex_;

    // Random number generator for election timeout
    std::mt19937 rng_;
};