#include <iostream>
#include <string>

#include "client.hpp"

int main(int argc, char** argv) {
    std::string host = "127.0.0.1";
    int port = 8080;

    if(argc >= 3) {
        host = argv[1];
        port = std::atoi(argv[2]);
    } else if(argc == 2) {
        std::cout << "usage: minikv_client [host] [port]\n";
        return 0;
    }

    Client client(host, port);
    if(!client.connect_to_server()) {
        return 1;
    }

    std::cout << "connected to " << host << ":" << port << ", type commands (SET/GET/DELETE/EXISTS), 'quit' to exit\n";
    client.run_repl();

    return 0;
}
