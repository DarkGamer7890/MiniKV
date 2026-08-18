#include "client.hpp"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <iostream>
#include <cstring>

Client::Client(const std::string& host, int port)
    : host_(host), port_(port), sock_fd_(-1) {}

Client::~Client() {
    if(sock_fd_ >= 0) close(sock_fd_);
}

bool Client::connect_to_server() {
    sock_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if(sock_fd_ < 0) {
        std::cerr << "could not create socket\n";
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port_));

    if(inet_pton(AF_INET, host_.c_str(), &addr.sin_addr) <= 0) {
        std::cerr << "invalid host address: " << host_ << "\n";
        return false;
    }

    if(connect(sock_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "could not connect to " << host_ << ":" << port_ << "\n";
        return false;
    }

    return true;
}

std::string Client::send_command(const std::string& line) {
    std::string msg = line + "\n";
    if(send(sock_fd_, msg.c_str(), msg.size(), 0) < 0) {
        return "ERR connection lost";
    }

    char buf[4096];
    ssize_t n = recv(sock_fd_, buf, sizeof(buf) - 1, 0);
    if(n <= 0) return "ERR connection lost";

    buf[n] = '\0';
    std::string response(buf);
    // strip trailing newline
    while(!response.empty() && (response.back() == '\n' || response.back() == '\r')) {
        response.pop_back();
    }
    return response;
}

void Client::run_repl() {
    std::string line;
    while(std::getline(std::cin, line)) {
        if(line.empty()) continue;
        if(line == "quit" || line == "exit") break;

        std::string response = send_command(line);
        std::cout << response << "\n";
    }
}
