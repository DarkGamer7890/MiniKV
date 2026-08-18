#pragma once

#include <vector>
#include <list>
#include <utility>
#include <functional>
#include <optional>
#include <cstddef>

// simple hash table with separate chaining, grows when load factor gets
// too high. not trying to beat std::unordered_map, just wanted to actually
// build one instead of hiding behind the STL for the whole project.
template<typename K, typename V>
class HashTable {
public:
    explicit HashTable(size_t initial_buckets = 16)
        : buckets_(initial_buckets), count_(0) {}

    void insert(const K& key, const V& value) {
        if(load_factor() > max_load_factor_) {
            resize(buckets_.size() * 2);
        }

        size_t idx = bucket_index(key);
        for(auto& kv : buckets_[idx]) {
            if(kv.first == key) {
                kv.second = value;
                return;
            }
        }
        buckets_[idx].emplace_back(key, value);
        ++count_;
    }

    void insert(const K& key, V&& value) {
        if(load_factor() > max_load_factor_) {
            resize(buckets_.size() * 2);
        }

        size_t idx = bucket_index(key);
        for(auto& kv : buckets_[idx]) {
            if(kv.first == key) {
                kv.second = std::move(value);
                return;
            }
        }
        buckets_[idx].emplace_back(key, std::move(value));
        ++count_;
    }

    bool find(const K& key, V& out) const {
        size_t idx = bucket_index(key);
        for(const auto& kv : buckets_[idx]) {
            if(kv.first == key) {
                out = kv.second;
                return true;
            }
        }
        return false;
    }

    bool contains(const K& key) const {
        size_t idx = bucket_index(key);
        for(const auto& kv : buckets_[idx]) {
            if(kv.first == key) return true;
        }
        return false;
    }

    bool erase(const K& key) {
        size_t idx = bucket_index(key);
        auto& chain = buckets_[idx];
        for(auto it = chain.begin(); it != chain.end(); ++it) {
            if(it->first == key) {
                chain.erase(it);
                --count_;
                return true;
            }
        }
        return false;
    }

    // lets callers iterate everything, used by WAL snapshotting and tests
    template<typename Fn>
    void for_each(Fn fn) const {
        for(const auto& chain : buckets_) {
            for(const auto& kv : chain) {
                fn(kv.first, kv.second);
            }
        }
    }

    size_t size() const { return count_; }
    size_t bucket_count() const { return buckets_.size(); }
    double load_factor() const {
        return buckets_.empty() ? 0.0 : static_cast<double>(count_) / buckets_.size();
    }

private:
    std::vector<std::list<std::pair<K, V>>> buckets_;
    size_t count_;
    static constexpr double max_load_factor_ = 0.75;

    size_t bucket_index(const K& key) const {
        return std::hash<K>{}(key) % buckets_.size();
    }

    void resize(size_t new_bucket_count) {
        std::vector<std::list<std::pair<K, V>>> new_buckets(new_bucket_count);
        for(auto& chain : buckets_) {
            for(auto& kv : chain) {
                size_t idx = std::hash<K>{}(kv.first) % new_bucket_count;
                new_buckets[idx].emplace_back(std::move(kv));
            }
        }
        buckets_ = std::move(new_buckets);
    }
};
