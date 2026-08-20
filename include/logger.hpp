#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <string>
#include <mutex>
#include <chrono>
#include <iostream>
#include <iomanip>

class Logger {
public:
    static Logger& getInstance() {
        static Logger instance;
        return instance;
    }

    // Disable copy/move
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void log(const std::string& clientAddress, 
             const std::string& method, 
             const std::string& path, 
             int statusCode, 
             size_t responseSize, 
             double processingTimeMs);

    void info(const std::string& message);
    void error(const std::string& message);

private:
    Logger() = default;
    std::mutex logMutex;
    
    std::string getCurrentTimeStr();
};

#define LOG_REQUEST(ip, method, path, status, size, time) \
    Logger::getInstance().log(ip, method, path, status, size, time)

#define LOG_INFO(msg) Logger::getInstance().info(msg)
#define LOG_ERROR(msg) Logger::getInstance().error(msg)

#endif
