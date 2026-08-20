#include "../include/server.hpp"
#include "../include/logger.hpp"
#include <iostream>
#include <csignal>
#include <string>

WebServer* globalServer = nullptr;

void signalHandler(int signum) {
    if (signum == SIGINT) {
        LOG_INFO("Interrupt signal (SIGINT) received.");
        if (globalServer) {
            globalServer->stop();
        }
    }
}

void printUsage(const char* progName) {
    std::cout << "Usage: " << progName << " [options]\n"
              << "Options:\n"
              << "  --port <port>       Port to listen on (default 8080)\n"
              << "  --root <dir>        Document root (default ./public)\n"
              << "  --threads <count>   Number of worker threads (default 4)\n";
}

int main(int argc, char* argv[]) {
    int port = 8080;
    std::string rootDir = "public";
    size_t threads = 4;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = std::stoi(argv[++i]);
        } else if (arg == "--root" && i + 1 < argc) {
            rootDir = argv[++i];
        } else if (arg == "--threads" && i + 1 < argc) {
            threads = std::stoi(argv[++i]);
        } else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown option: " << arg << "\n";
            printUsage(argv[0]);
            return 1;
        }
    }

    signal(SIGINT, signalHandler);

    WebServer server(port, rootDir, threads);
    globalServer = &server;
    
    server.start();

    return 0;
}