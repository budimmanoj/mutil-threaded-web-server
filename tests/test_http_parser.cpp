#include <gtest/gtest.h>
#include "../include/http_request.hpp"
#include "../include/http_response.hpp"

TEST(HttpParserTest, ValidGetRequest) {
    std::string raw = "GET /index.html HTTP/1.1\r\nHost: localhost\r\nConnection: keep-alive\r\n\r\n";
    auto req = HttpRequest::parse(raw);
    
    ASSERT_TRUE(req.has_value());
    EXPECT_EQ(req->method, "GET");
    EXPECT_EQ(req->path, "/index.html");
    EXPECT_EQ(req->version, "HTTP/1.1");
    EXPECT_EQ(req->headers["host"], "localhost");
    EXPECT_EQ(req->headers["connection"], "keep-alive");
    EXPECT_TRUE(req->keepAlive());
}

TEST(HttpParserTest, ValidHeadRequest) {
    std::string raw = "HEAD / HTTP/1.1\r\nHost: localhost\r\n\r\n";
    auto req = HttpRequest::parse(raw);
    
    ASSERT_TRUE(req.has_value());
    EXPECT_EQ(req->method, "HEAD");
    EXPECT_EQ(req->path, "/");
    EXPECT_EQ(req->version, "HTTP/1.1");
    EXPECT_TRUE(req->keepAlive());
}

TEST(HttpParserTest, MalformedRequestLine) {
    std::string raw = "GET /index.html\r\nHost: localhost\r\n\r\n"; // Missing HTTP version
    auto req = HttpRequest::parse(raw);
    EXPECT_FALSE(req.has_value());
}

TEST(HttpParserTest, MalformedHeaders) {
    std::string raw = "GET / HTTP/1.1\r\nHost localhost\r\n\r\n"; // Missing colon
    auto req = HttpRequest::parse(raw);
    EXPECT_FALSE(req.has_value());
}

TEST(HttpParserTest, EmptyRequest) {
    std::string raw = "";
    auto req = HttpRequest::parse(raw);
    EXPECT_FALSE(req.has_value());
}

TEST(HttpResponseTest, MakeError) {
    auto res = HttpResponse::makeError(404, "Not Found", false);
    EXPECT_EQ(res.statusCode, 404);
    EXPECT_EQ(res.statusText, "Not Found");
    EXPECT_FALSE(res.keepAlive);
    EXPECT_EQ(res.contentType, "text/html");
    
    std::string serialized = res.serialize();
    EXPECT_TRUE(serialized.find("HTTP/1.1 404 Not Found") != std::string::npos);
    EXPECT_TRUE(serialized.find("Connection: close") != std::string::npos);
}
