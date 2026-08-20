#include "../include/logger.hpp"
#include <sstream>

std::string Logger::getCurrentTimeStr() {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

void Logger::log(const std::string& clientAddress, 
                 const std::string& method, 
                 const std::string& path, 
                 int statusCode, 
                 size_t responseSize, 
                 double processingTimeMs) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << "[" << getCurrentTimeStr() << "] "
              << clientAddress << " "
              << method << " "
              << path << " "
              << statusCode << " "
              << responseSize << "B "
              << processingTimeMs << "ms\n";
}

void Logger::info(const std::string& message) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cout << "[" << getCurrentTimeStr() << "] [INFO] " << message << "\n";
}

void Logger::error(const std::string& message) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::cerr << "[" << getCurrentTimeStr() << "] [ERROR] " << message << "\n";
}
