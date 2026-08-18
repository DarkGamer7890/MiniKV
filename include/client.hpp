#pragma once

#include <string>

// tiny REPL client, connects once and lets you type commands interactively
class Client {
public:
    Client(const std::string& host, int port);
    ~Client();

    bool connect_to_server();
    void run_repl();

    // sends a single line and returns the server's reply, useful for tests
    std::string send_command(const std::string& line);

private:
    std::string host_;
    int port_;
    int sock_fd_;
};
