#ifndef SERVER_HPP
#define SERVER_HPP

#include <string>
#include <atomic>
#include <memory>
#include "thread_pool.hpp"

class WebServer {
public:
    WebServer(int port, const std::string& rootDir, size_t threadCount = 4);
    ~WebServer();

    // Disable copy/move
    WebServer(const WebServer&) = delete;
    WebServer& operator=(const WebServer&) = delete;

    void start();
    void stop();

private:
    int port;
    std::string rootDir;
    
    std::atomic<bool> isRunning;
    int serverFd;
    
    std::unique_ptr<ThreadPool> threadPool;

    void acceptLoop();
    void handleConnection(int clientSocket);
};

#endif