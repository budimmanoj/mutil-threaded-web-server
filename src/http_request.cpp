#include "../include/http_request.hpp"
#include <sstream>
#include <algorithm>

// Trim whitespace from a string
static std::string trim(const std::string& str) {
    auto start = std::find_if_not(str.begin(), str.end(), ::isspace);
    auto end = std::find_if_not(str.rbegin(), str.rend(), ::isspace).base();
    return (start < end) ? std::string(start, end) : "";
}

std::optional<HttpRequest> HttpRequest::parse(const std::string& rawRequest) {
    HttpRequest request;
    
    std::istringstream stream(rawRequest);
    std::string line;
    
    // 1. Parse Request Line
    if (!std::getline(stream, line)) {
        return std::nullopt;
    }
    
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    
    std::istringstream requestLineStream(line);
    if (!(requestLineStream >> request.method >> request.path >> request.version)) {
        return std::nullopt;
    }
    
    // Ensure method and path are present and version starts with HTTP
    if (request.method.empty() || request.path.empty() || request.version.find("HTTP") != 0) {
        return std::nullopt;
    }
    
    // 2. Parse Headers
    while (std::getline(stream, line) && line != "\r" && !line.empty()) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        
        auto colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string key = line.substr(0, colonPos);
            std::string value = line.substr(colonPos + 1);
            
            // Transform key to lowercase for case-insensitive lookup
            std::transform(key.begin(), key.end(), key.begin(), ::tolower);
            
            request.headers[trim(key)] = trim(value);
        } else {
            // Malformed header
            return std::nullopt;
        }
    }
    
    return request;
}

bool HttpRequest::keepAlive() const {
    auto it = headers.find("connection");
    if (it != headers.end()) {
        std::string val = it->second;
        std::transform(val.begin(), val.end(), val.begin(), ::tolower);
        if (val == "keep-alive") {
            return true;
        }
        if (val == "close") {
            return false;
        }
    }
    
    // Default HTTP/1.1 is keep-alive
    if (version == "HTTP/1.1") {
        return true;
    }
    return false;
}
