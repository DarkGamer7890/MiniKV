#include "../include/kv_store.hpp"

void KVStore::set(const std::string& key, const std::string& value) {
    data[key] = value;
}

std::string KVStore::get(const std::string& key) const {
    auto it = data.find(key);

    if (it == data.end()) {
        return "";
    }

    return it->second;
}

bool KVStore::remove(const std::string& key) {
    return data.erase(key) > 0;
}

bool KVStore::contains(const std::string& key) const {
    return data.find(key) != data.end();
}