#pragma once
#include <string>
#include <unordered_map>
#include <optional>
#include <mutex>
#include <fstream>

class WriteAheadLog {
public:
    explicit WriteAheadLog(const std::string& filename);
    void append(const std::string& operation, const std::string& key, const std::string& value);
    void recover(std::unordered_map<std::string, std::string>& store);
private:
    std::ofstream logFile_;
    std::string filename_;
};

class StorageEngine {
public:
    explicit StorageEngine(const std::string& walPath = "wal.log");
    bool put(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key);
    bool remove(const std::string& key);
    size_t size() const;
private:
    std::unordered_map<std::string, std::string> store_;
    WriteAheadLog wal_;
    mutable std::mutex mutex_;
};
