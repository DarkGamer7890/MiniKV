#pragma once

#include <string>
#include <fstream>
#include <mutex>

class KVStore;

// dead simple append only log. every mutating op gets written here before
// it touches the in memory store, so if the process dies we can rebuild
// state by replaying the file on startup. format is one op per line:
//   SET <key> <value>
//   DEL <key>
// values can't contain spaces or newlines with this format, that's a
// known limitation, not trying to build a real serialization format here.
class WAL {
public:
    explicit WAL(const std::string& path);
    ~WAL();

    void log_set(const std::string& key, const std::string& value);
    void log_remove(const std::string& key);

    // reads the log file from the start and applies every op to store,
    // meant to be called once at startup before the server accepts
    // connections
    void replay(KVStore& store);

private:
    std::string path_;
    std::ofstream out_;
    std::mutex mtx_;
};
