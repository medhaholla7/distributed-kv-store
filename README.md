# Distributed Key-Value Store

A fault-tolerant distributed key-value store built from scratch in C++, implementing the Raft consensus algorithm for leader election and log replication.

## Architecture
Client
↓
REST API Layer
↓
┌─────────────────────────────────┐
│ Node 1 │ Node 2 │ Node 3 │ ← Raft Cluster
│ (Leader) │(Follower)│(Follower)│
└─────────────────────────────────┘
↓
Consistent Hash Ring (data partitioning)
↓
Storage Engine (WAL + In-memory HashMap
## Features

- **Raft Consensus** — leader election, log replication, fault tolerance
- **Consistent Hashing** — data partitioning across nodes with 150 virtual nodes per physical node
- **Write-Ahead Log (WAL)** — crash recovery, data durability
- **Thread-safe Storage Engine** — concurrent reads and writes with mutex locking
- **Automatic Failover** — randomised election timeouts (150-300ms) prevent split votes

## Tech Stack

- **Language:** C++17
- **Build System:** CMake
- **Concurrency:** std::thread, std::mutex, std::atomic
- **Hashing:** std::hash with consistent ring topology

## Building

```bash
mkdir build && cd build
cmake ..
make
./kvstore
```

## Components

### Storage Engine
Thread-safe in-memory key-value store backed by a Write-Ahead Log for crash recovery. On startup, replays the WAL to restore previous state.

### Consistent Hash Ring
Distributes keys across nodes using consistent hashing with virtual nodes to ensure even distribution and minimal key remapping when nodes are added or removed.

### Raft Node
Implements the Raft consensus algorithm:
- **Leader Election** — randomised timeouts prevent split votes
- **Log Replication** — leader replicates entries to followers before committing
- **Term Tracking** — logical clock to detect stale leaders

## Example Output
=== Storage Engine Test ===
WAL recovery complete. Loaded 0 keys.
name: Medha
university: deleted successfully
Total keys: 2

=== Consistent Hashing Test ===
[Ring] Added node: node-1 (150 virtual nodes)
[Ring] Added node: node-2 (150 virtual nodes)
[Ring] Added node: node-3 (150 virtual nodes)
user:1 -> node-2
user:2 -> node-1
product:1 -> node-3

=== Raft Node Test ===
[node-1] Started as FOLLOWER (term 0)
[node-1] Became LEADER for term 1
Node state: LEADER
Current term: 1
