#include "../include/http_response.hpp"
#include <sstream>
#include <fstream>

HttpResponse HttpResponse::makeError(int code, const std::string& text, bool keepAlive) {
    HttpResponse res;
    res.statusCode = code;
    res.statusText = text;
    res.contentType = "text/html";
    res.body = "<html><body><h1>" + std::to_string(code) + " " + text + "</h1></body></html>";
    res.contentLength = res.body.size();
    res.keepAlive = keepAlive;
    return res;
}

std::string HttpResponse::getMimeType(const std::string& filePath) {
    auto dotPos = filePath.find_last_of('.');
    if (dotPos == std::string::npos) return "application/octet-stream";
    
    std::string ext = filePath.substr(dotPos);
    if (ext == ".html" || ext == ".htm") return "text/html";
    if (ext == ".css") return "text/css";
    if (ext == ".js") return "application/javascript";
    if (ext == ".png") return "image/png";
    if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
    if (ext == ".gif") return "image/gif";
    if (ext == ".txt") return "text/plain";
    if (ext == ".json") return "application/json";
    
    return "application/octet-stream";
}

bool HttpResponse::isSafePath(const std::string& path) {
    // Prevent directory traversal
    return path.find("..") == std::string::npos;
}

HttpResponse HttpResponse::serveFile(const HttpRequest& req, const std::string& rootDir) {
    bool ka = req.keepAlive();
    
    if (req.method != "GET" && req.method != "HEAD") {
        return makeError(405, "Method Not Allowed", ka);
    }
    
    if (!isSafePath(req.path)) {
        return makeError(403, "Forbidden", ka);
    }
    
    std::string resolvedPath = req.path;
    if (resolvedPath == "/") {
        resolvedPath = "/index.html";
    }
    
    std::string fullPath = rootDir + resolvedPath;
    
    std::ifstream file(fullPath, std::ios::binary);
    if (!file) {
        return makeError(404, "Not Found", ka);
    }
    
    HttpResponse res;
    res.statusCode = 200;
    res.statusText = "OK";
    res.contentType = getMimeType(fullPath);
    res.keepAlive = ka;
    
    if (req.method == "GET") {
        std::ostringstream ss;
        ss << file.rdbuf();
        res.body = ss.str();
        res.contentLength = res.body.size();
    } else if (req.method == "HEAD") {
        file.seekg(0, std::ios::end);
        res.contentLength = file.tellg();
    }
    
    return res;
}

std::string HttpResponse::serialize() const {
    std::ostringstream out;
    out << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << contentLength << "\r\n"
        << "Connection: " << (keepAlive ? "keep-alive" : "close") << "\r\n\r\n"
        << body;
    return out.str();
}
