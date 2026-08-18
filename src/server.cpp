#include "server.hpp"

#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>

Server::Server(int port, KVStore& store, WAL& wal, size_t num_worker_threads)
    : port_(port), listen_fd_(-1), store_(store), wal_(wal),
      pool_(num_worker_threads), running_(false) {}

void Server::run() {
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if(listen_fd_ < 0) {
        throw std::runtime_error("socket() failed");
    }

    // avoids "address already in use" when restarting quickly during dev
    int opt = 1;
    setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(port_));

    if(bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        close(listen_fd_);
        throw std::runtime_error("bind() failed, is the port already in use?");
    }

    if(listen(listen_fd_, 128) < 0) {
        close(listen_fd_);
        throw std::runtime_error("listen() failed");
    }

    running_ = true;
    std::cout << "MiniKV server listening on :" << port_ << "\n";

    while(running_) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(listen_fd_, reinterpret_cast<sockaddr*>(&client_addr), &client_len);

        if(client_fd < 0) {
            if(!running_) break; // stop() closed the socket out from under us
            continue;
        }

        // disable nagle, we're sending small responses and want them out
        // immediately rather than buffered
        int one = 1;
        setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

        pool_.submit([this, client_fd]{ handle_client(client_fd); });
    }
}

void Server::stop() {
    running_ = false;
    if(listen_fd_ >= 0) {
        shutdown(listen_fd_, SHUT_RDWR);
        close(listen_fd_);
        listen_fd_ = -1;
    }
}

void Server::handle_client(int client_fd) {
    // read in chunks, split on newlines, one command per line
    std::string buffer;
    char chunk[4096];

    while(true) {
        ssize_t n = recv(client_fd, chunk, sizeof(chunk), 0);
        if(n <= 0) break; // client closed the connection or error

        buffer.append(chunk, static_cast<size_t>(n));

        size_t pos;
        while((pos = buffer.find('\n')) != std::string::npos) {
            std::string line = buffer.substr(0, pos);
            buffer.erase(0, pos + 1);

            if(!line.empty() && line.back() == '\r') line.pop_back();
            if(line.empty()) continue;

            std::string response = handle_command(line);
            response += "\n";
            send(client_fd, response.c_str(), response.size(), 0);
        }
    }

    close(client_fd);
}

std::string Server::handle_command(const std::string& line) {
    std::istringstream iss(line);
    std::string cmd;
    iss >> cmd;

    for(auto& c : cmd) c = static_cast<char>(::toupper(c));

    if(cmd == "SET") {
        std::string key, value;
        iss >> key >> value;
        if(key.empty() || value.empty()) return "ERR usage: SET key value";
        wal_.log_set(key, value);
        store_.set(key, value);
        return "OK";
    }

    if(cmd == "GET") {
        std::string key;
        iss >> key;
        if(key.empty()) return "ERR usage: GET key";
        std::string value;
        if(store_.get(key, value)) return value;
        return "(nil)";
    }

    if(cmd == "DELETE" || cmd == "DEL") {
        std::string key;
        iss >> key;
        if(key.empty()) return "ERR usage: DELETE key";
        bool existed = store_.remove(key);
        if(existed) wal_.log_remove(key);
        return existed ? "OK" : "(nil)";
    }

    if(cmd == "EXISTS") {
        std::string key;
        iss >> key;
        if(key.empty()) return "ERR usage: EXISTS key";
        return store_.contains(key) ? "1" : "0";
    }

    return "ERR unknown command '" + cmd + "'";
}
