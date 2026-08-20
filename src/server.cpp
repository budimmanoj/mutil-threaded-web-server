#include "../include/server.hpp"
#include "../include/logger.hpp"
#include "../include/http_request.hpp"
#include "../include/http_response.hpp"

#include <iostream>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <poll.h>

WebServer::WebServer(int port, const std::string& rootDir, size_t threadCount)
    : port(port), rootDir(rootDir), isRunning(false), serverFd(-1) {
    threadPool = std::make_unique<ThreadPool>(threadCount);
}

WebServer::~WebServer() {
    stop();
}

void WebServer::stop() {
    if (isRunning.exchange(false)) {
        LOG_INFO("Stopping server...");
        
        if (serverFd != -1) {
            close(serverFd);
            serverFd = -1;
        }
        
        threadPool->shutdown();
        LOG_INFO("Server stopped safely.");
    }
}

void WebServer::start() {
    serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd == -1) {
        LOG_ERROR("socket creation failed");
        return;
    }

    int opt = 1;
    if (setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        LOG_ERROR("setsockopt failed");
        close(serverFd);
        return;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(serverFd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        LOG_ERROR("bind failed");
        close(serverFd);
        return;
    }

    if (listen(serverFd, SOMAXCONN) < 0) {
        LOG_ERROR("listen failed");
        close(serverFd);
        return;
    }

    isRunning = true;
    LOG_INFO("Server running on http://localhost:" + std::to_string(port));

    acceptLoop();
}

void WebServer::acceptLoop() {
    while (isRunning) {
        struct pollfd pfd;
        pfd.fd = serverFd;
        pfd.events = POLLIN;
        
        int pollResult = poll(&pfd, 1, 100); // 100ms timeout
        
        if (pollResult < 0) {
            if (errno == EINTR) continue; // interrupted by signal
            LOG_ERROR("poll failed");
            break;
        }
        
        if (pollResult == 0) continue; // timeout, check isRunning again
        
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverFd, (struct sockaddr*)&clientAddr, &clientLen);
        
        if (clientSocket < 0) {
            if (!isRunning) break;
            LOG_ERROR("accept failed");
            continue;
        }

        // Pass connection to thread pool
        threadPool->enqueue([this, clientSocket]() {
            handleConnection(clientSocket);
        });
    }
}

void WebServer::handleConnection(int clientSocket) {
    // Get client IP for logging
    sockaddr_in clientAddr{};
    socklen_t addrLen = sizeof(clientAddr);
    std::string clientIp = "unknown";
    if (getpeername(clientSocket, (struct sockaddr*)&clientAddr, &addrLen) == 0) {
        clientIp = inet_ntoa(clientAddr.sin_addr);
    }
    
    // Set socket timeout for keep-alive read
    struct timeval tv;
    tv.tv_sec = 5; // 5 seconds keep-alive timeout
    tv.tv_usec = 0;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);
    
    bool keepAlive = true;
    int requestCount = 0;
    const int MAX_REQUESTS = 100;
    
    while (keepAlive && requestCount < MAX_REQUESTS && isRunning) {
        char buffer[4096];
        int bytesRead = read(clientSocket, buffer, sizeof(buffer) - 1);
        
        if (bytesRead <= 0) {
            // timeout, error, or client closed connection
            break;
        }
        
        buffer[bytesRead] = '\0';
        std::string rawRequest(buffer);
        
        auto start_time = std::chrono::high_resolution_clock::now();
        
        auto reqOpt = HttpRequest::parse(rawRequest);
        HttpResponse res;
        
        std::string method = "-", path = "-";
        
        if (!reqOpt) {
            res = HttpResponse::makeError(400, "Bad Request", false);
            keepAlive = false;
        } else {
            HttpRequest req = reqOpt.value();
            method = req.method;
            path = req.path;
            
            res = HttpResponse::serveFile(req, rootDir);
            keepAlive = res.keepAlive;
        }
        
        std::string resStr = res.serialize();
        send(clientSocket, resStr.c_str(), resStr.size(), 0);
        
        auto end_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed = end_time - start_time;
        
        LOG_REQUEST(clientIp, method, path, res.statusCode, res.contentLength, elapsed.count());
        
        requestCount++;
    }
    
    close(clientSocket);
}