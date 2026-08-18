#pragma once

#include <string>
#include <array>
#include <mutex>
#include <optional>
#include <functional>

#include "hash_table.hpp"

// the actual store. instead of one big lock around a single hash table
// (which would kill throughput once you have more than a couple threads
// hammering it) keys get spread across a fixed number of shards, each
// with its own hash table and its own mutex. two threads touching
// different shards never block each other.
class KVStore {
public:
    static constexpr size_t kShardCount = 16;

    KVStore() : shards_() {}

    void set(const std::string& key, const std::string& value) {
        auto& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mtx);
        shard.table.insert(key, value);
    }

    bool get(const std::string& key, std::string& out) const {
        auto& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mtx);
        return shard.table.find(key, out);
    }

    bool remove(const std::string& key) {
        auto& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mtx);
        return shard.table.erase(key);
    }

    bool contains(const std::string& key) const {
        auto& shard = shard_for(key);
        std::lock_guard<std::mutex> lock(shard.mtx);
        return shard.table.contains(key);
    }

    size_t size() const {
        size_t total = 0;
        for(auto& shard : shards_) {
            std::lock_guard<std::mutex> lock(shard.mtx);
            total += shard.table.size();
        }
        return total;
    }

    // walks every shard under its lock, used for WAL replay verification
    // and for snapshotting to the mmap backend. not cheap, don't call it
    // on a hot path.
    void for_each(const std::function<void(const std::string&, const std::string&)>& fn) const {
        for(auto& shard : shards_) {
            std::lock_guard<std::mutex> lock(shard.mtx);
            shard.table.for_each(fn);
        }
    }

private:
    struct Shard {
        mutable std::mutex mtx;
        HashTable<std::string, std::string> table;

        Shard() = default;
        // mutex isn't movable/copyable so std::array needs the default
        // constructor path, this is just here so the type is well formed
        Shard(const Shard&) = delete;
        Shard& operator=(const Shard&) = delete;
    };

    std::array<Shard, kShardCount> shards_;

    Shard& shard_for(const std::string& key) {
        size_t idx = std::hash<std::string>{}(key) % kShardCount;
        return shards_[idx];
    }

    const Shard& shard_for(const std::string& key) const {
        size_t idx = std::hash<std::string>{}(key) % kShardCount;
        return shards_[idx];
    }
};
