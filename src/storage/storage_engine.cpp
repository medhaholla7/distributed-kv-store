#include "storage_engine.h"
#include <iostream>
#include <sstream>

WriteAheadLog::WriteAheadLog(const std::string& filename) : filename_(filename) {
    logFile_.open(filename, std::ios::app);
    if (!logFile_.is_open()) {
        throw std::runtime_error("Failed to open WAL file: " + filename);
    }
}

void WriteAheadLog::append(const std::string& operation, 
                            const std::string& key, 
                            const std::string& value) {
    logFile_ << operation << " " << key << " " << value << "\n";
    logFile_.flush();
}

void WriteAheadLog::recover(std::unordered_map<std::string, std::string>& store) {
    std::ifstream inFile(filename_);
    if (!inFile.is_open()) return;
    
    std::string operation, key, value;
    while (inFile >> operation >> key) {
        if (operation == "PUT") {
            inFile >> value;
            store[key] = value;
        } else if (operation == "DELETE") {
            store.erase(key);
        }
    }
    std::cout << "WAL recovery complete. Loaded " << store.size() << " keys.\n";
}

StorageEngine::StorageEngine(const std::string& walPath) : wal_(walPath) {
    wal_.recover(store_);
}

bool StorageEngine::put(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mutex_);
    wal_.append("PUT", key, value);
    store_[key] = value;
    return true;
}

std::optional<std::string> StorageEngine::get(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = store_.find(key);
    if (it == store_.end()) return std::nullopt;
    return it->second;
}

bool StorageEngine::remove(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (store_.find(key) == store_.end()) return false;
    wal_.append("DELETE", key, "");
    store_.erase(key);
    return true;
}

size_t StorageEngine::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return store_.size();
}
