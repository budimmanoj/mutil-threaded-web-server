#ifndef HTTP_RESPONSE_HPP
#define HTTP_RESPONSE_HPP

#include <string>
#include "http_request.hpp"

struct HttpResponse {
    int statusCode;
    std::string statusText;
    std::string contentType;
    std::string body;
    size_t contentLength = 0;
    bool keepAlive;

    // Build standard error responses
    static HttpResponse makeError(int code, const std::string& text, bool keepAlive);
    
    // Serve a file or return 404
    static HttpResponse serveFile(const HttpRequest& req, const std::string& rootDir);
    
    // Serialize to raw string for socket transmission
    std::string serialize() const;
    
private:
    static std::string getMimeType(const std::string& filePath);
    static bool isSafePath(const std::string& path);
};

#endif
