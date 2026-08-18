#pragma once

#include <string>
#include <atomic>

#include "kv_store.hpp"
#include "thread_pool.hpp"
#include "wal.hpp"

// plain POSIX socket TCP server. accept loop runs on the calling thread,
// every accepted connection gets handed off to the thread pool so one
// slow/idle client can't stall everyone else.
class Server {
public:
    Server(int port, KVStore& store, WAL& wal, size_t num_worker_threads = 4);

    // blocks forever (until stop() is called from another thread)
    void run();
    void stop();

private:
    int port_;
    int listen_fd_;
    KVStore& store_;
    WAL& wal_;
    ThreadPool pool_;
    std::atomic<bool> running_;

    void handle_client(int client_fd);
    std::string handle_command(const std::string& line);
};
