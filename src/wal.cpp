#include "wal.hpp"
#include "kv_store.hpp"

#include <fstream>
#include <sstream>
#include <iostream>

WAL::WAL(const std::string& path) : path_(path) {
    // open for append, create it if it doesn't exist yet
    out_.open(path_, std::ios::out | std::ios::app);
    if(!out_.is_open()) {
        std::cerr << "warning: could not open wal file " << path_ << ", running without persistence\n";
    }
}

WAL::~WAL() {
    if(out_.is_open()) out_.close();
}

void WAL::log_set(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mtx_);
    if(!out_.is_open()) return;
    out_ << "SET " << key << " " << value << "\n";
    out_.flush();
}

void WAL::log_remove(const std::string& key) {
    std::lock_guard<std::mutex> lock(mtx_);
    if(!out_.is_open()) return;
    out_ << "DEL " << key << "\n";
    out_.flush();
}

void WAL::replay(KVStore& store) {
    std::ifstream in(path_);
    if(!in.is_open()) return;

    std::string line;
    size_t applied = 0;
    while(std::getline(in, line)) {
        if(line.empty()) continue;

        std::istringstream iss(line);
        std::string op;
        iss >> op;

        if(op == "SET") {
            std::string key, value;
            iss >> key >> value;
            store.set(key, value);
            ++applied;
        } else if(op == "DEL") {
            std::string key;
            iss >> key;
            store.remove(key);
            ++applied;
        }
        // anything else is a corrupted line, just skip it instead of
        // crashing the whole recovery
    }

    if(applied > 0) {
        std::cerr << "replayed " << applied << " ops from " << path_ << "\n";
    }
}
