#include <iostream>
#include <string>
#include <cstring>
#include <csignal>

#include "kv_store.hpp"
#include "wal.hpp"
#include "server.hpp"

namespace {
Server* g_server = nullptr;

void handle_sigint(int) {
    std::cout << "\nshutting down...\n";
    if(g_server) g_server->stop();
}
}

int main(int argc, char** argv) {
    int port = 8080;
    std::string wal_path = "minikv.log";
    size_t threads = 4;

    for(int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if(arg == "--port" && i + 1 < argc) {
            port = std::atoi(argv[++i]);
        } else if(arg == "--wal" && i + 1 < argc) {
            wal_path = argv[++i];
        } else if(arg == "--threads" && i + 1 < argc) {
            threads = static_cast<size_t>(std::atoi(argv[++i]));
        } else if(arg == "--help") {
            std::cout << "usage: minikv_server [--port N] [--wal path] [--threads N]\n";
            return 0;
        }
    }

    KVStore store;
    WAL wal(wal_path);

    std::cout << "loading wal from " << wal_path << "\n";
    wal.replay(store);
    std::cout << "store has " << store.size() << " keys after replay\n";

    Server server(port, store, wal, threads);
    g_server = &server;
    std::signal(SIGINT, handle_sigint);

    try {
        server.run();
    } catch(const std::exception& e) {
        std::cerr << "server error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
