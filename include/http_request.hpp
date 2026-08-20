#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP

#include <string>
#include <unordered_map>
#include <optional>

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
    std::unordered_map<std::string, std::string> headers;

    // Parses a raw HTTP request string into an HttpRequest object.
    // Returns std::nullopt if the request is malformed.
    static std::optional<HttpRequest> parse(const std::string& rawRequest);
    
    // Checks if connection should be kept alive
    bool keepAlive() const;
};

#endif
