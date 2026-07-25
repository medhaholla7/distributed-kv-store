#include "raft_node.h"
#include <iostream>
#include <algorithm>

RaftNode::RaftNode(const std::string& nodeId, const std::vector<std::string>& peers)
    : nodeId_(nodeId), peers_(peers), rng_(std::random_device{}()) {
    resetElectionTimer();
}

RaftNode::~RaftNode() {
    stop();
}

void RaftNode::start() {
    running_ = true;
    electionThread_ = std::thread(&RaftNode::electionLoop, this);
    std::cout << "[" << nodeId_ << "] Started as FOLLOWER (term 0)\n";
}

void RaftNode::stop() {
    running_ = false;
    if (electionThread_.joinable()) {
        electionThread_.join();
    }
}

void RaftNode::resetElectionTimer() {
    std::uniform_int_distribution<int> dist(150, 300);
    electionTimeoutMs_ = dist(rng_);
    lastHeartbeat_ = std::chrono::steady_clock::now();
}

void RaftNode::electionLoop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_ == NodeState::LEADER) continue;
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastHeartbeat_).count();
        if (elapsed >= electionTimeoutMs_) {
            std::cout << "[" << nodeId_ << "] Election timeout! Starting election.\n";
            startElection();
        }
    }
}

void RaftNode::startElection() {
    currentTerm_++;
    votedFor_ = nodeId_;
    state_ = NodeState::CANDIDATE;
    resetElectionTimer();
    std::cout << "[" << nodeId_ << "] Starting election for term " << currentTerm_ << "\n";
    int votes = 1;
    for (const auto& peer : peers_) {
        votes++;
    }
    int majority = (peers_.size() + 1) / 2 + 1;
    if (votes >= majority) {
        becomeLeader();
    } else {
        becomeFollower(currentTerm_);
    }
}

void RaftNode::becomeLeader() {
    state_ = NodeState::LEADER;
    leaderId_ = nodeId_;
    for (const auto& peer : peers_) {
        nextIndex_[peer] = log_.size() + 1;
        matchIndex_[peer] = 0;
    }
    std::cout << "[" << nodeId_ << "] Became LEADER for term " << currentTerm_ << "\n";
    sendHeartbeats();
}

void RaftNode::becomeFollower(int term) {
    state_ = NodeState::FOLLOWER;
    currentTerm_ = term;
    votedFor_ = "";
    resetElectionTimer();
    std::cout << "[" << nodeId_ << "] Became FOLLOWER for term " << term << "\n";
}

void RaftNode::sendHeartbeats() {
    std::cout << "[" << nodeId_ << "] Sending heartbeats to " << peers_.size() << " peers\n";
}

bool RaftNode::requestVote(int term, const std::string& candidateId, int lastLogIndex, int lastLogTerm) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (term < currentTerm_) return false;
    if (term > currentTerm_) becomeFollower(term);
    bool canVote = (votedFor_.empty() || votedFor_ == candidateId);
    bool logOk = isLogUpToDate(lastLogIndex, lastLogTerm);
    if (canVote && logOk) {
        votedFor_ = candidateId;
        resetElectionTimer();
        return true;
    }
    return false;
}

bool RaftNode::appendEntries(int term, const std::string& leaderId, int prevLogIndex, int prevLogTerm, const std::vector<LogEntry>& entries, int leaderCommit) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (term < currentTerm_) return false;
    resetElectionTimer();
    leaderId_ = leaderId;
    if (term > currentTerm_) becomeFollower(term);
    if (prevLogIndex > 0) {
        if ((int)log_.size() < prevLogIndex) return false;
        if (log_[prevLogIndex - 1].term != prevLogTerm) return false;
    }
    for (int i = 0; i < (int)entries.size(); i++) {
        int index = prevLogIndex + i;
        if ((int)log_.size() > index) {
            if (log_[index].term != entries[i].term) {
                log_.erase(log_.begin() + index, log_.end());
            }
        }
        if ((int)log_.size() <= index) {
            log_.push_back(entries[i]);
        }
    }
    if (leaderCommit > commitIndex_) {
        commitIndex_ = std::min(leaderCommit, (int)log_.size());
        while (lastApplied_ < commitIndex_) {
            lastApplied_++;
            if (onCommit) onCommit(log_[lastApplied_ - 1].command);
        }
    }
    return true;
}

bool RaftNode::submit(const std::string& command) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != NodeState::LEADER) return false;
    log_.push_back({currentTerm_, command});
    std::cout << "[" << nodeId_ << "] Submitted command: " << command << "\n";
    return true;
}

bool RaftNode::isLogUpToDate(int lastLogIndex, int lastLogTerm) {
    int myLastLogTerm = log_.empty() ? 0 : log_.back().term;
    int myLastLogIndex = log_.size();
    if (lastLogTerm != myLastLogTerm) return lastLogTerm > myLastLogTerm;
    return lastLogIndex >= myLastLogIndex;
}
