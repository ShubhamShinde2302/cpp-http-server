#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <cstring>
#include <thread>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
    std::map<std::string, std::string> headers;
    std::string body;
};

std::vector<std::string> split(const std::string& str, const std::string& delimiter) {
    std::vector<std::string> tokens;
    size_t start = 0;
    size_t end = str.find(delimiter);

    while (end != std::string::npos) {
        tokens.push_back(str.substr(start, end - start));
        start = end + delimiter.length();
        end = str.find(delimiter, start);
    }
    tokens.push_back(str.substr(start));
    return tokens;
}

HttpRequest parseRequest(const std::string& rawRequest) {
    HttpRequest req;
    std::vector<std::string> lines = split(rawRequest, "\r\n");
    if (lines.empty()) return req;
    
    std::vector<std::string> parts = split(lines[0], " ");
    if (parts.size() >= 3) {
        req.method = parts[0];
        req.path = parts[1];
        req.version = parts[2];
    }
    
    size_t i = 1;
    while (i < lines.size() && !lines[i].empty()) {
        size_t colonPos = lines[i].find(": ");
        if (colonPos != std::string::npos) {
            std::string key = lines[i].substr(0, colonPos);
            std::string value = lines[i].substr(colonPos + 2);
            req.headers[key] = value;
        }
        i++;
    }
    return req;
}

std::string buildResponse(const std::string& status, const std::string& contentType, const std::string& body) {
    return "HTTP/1.1 " + status + "\r\n"
           "Content-Type: " + contentType + "\r\n"
           "Content-Length: " + std::to_string(body.size()) + "\r\n"
           "\r\n" +
           body;
}

std::string getMimeType(const std::string& path) {
    size_t dotPos = path.find_last_of('.');
    if (dotPos == std::string::npos) {
        return "application/octet-stream";
    }

    std::string ext = path.substr(dotPos);

    if (ext == ".html") return "text/html";
    if (ext == ".css")  return "text/css";
    if (ext == ".js")   return "application/javascript";
    if (ext == ".png")  return "image/png";
    if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
    if (ext == ".gif")  return "image/gif";
    if (ext == ".json") return "application/json";
    if (ext == ".txt")  return "text/plain";

    return "application/octet-stream";
}

bool serveStaticFile(const std::string& requestPath, std::string& outContent, std::string& outMimeType) {
    std::string path = requestPath;
    if (path == "/") {
        path = "/index.html";
    }

    if (path.find("..") != std::string::npos) {
        return false;
    }

    std::string fullPath = "public" + path;
    std::ifstream file(fullPath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    outContent = buffer.str();
    outMimeType = getMimeType(fullPath);
    return true;
}

std::string handleRequest(const HttpRequest& req) {
    if (req.method == "GET" && req.path == "/hello") {
        return buildResponse("200 OK", "text/plain", "Welcome to my server!");
    }

    if (req.method == "GET" && req.path == "/about") {
        return buildResponse("200 OK", "text/plain", "This is a C++ HTTP server.");
    }

    if (req.method == "GET") {
        std::string content, mimeType;
        if (serveStaticFile(req.path, content, mimeType)) {
            return buildResponse("200 OK", mimeType, content);
        }
    }

    return buildResponse("404 Not Found", "text/plain", "404 - Page not found");
}

void handleClient(int client_fd) {
    char buffer[4096] = {0};
    read(client_fd, buffer, sizeof(buffer) - 1);
    std::string rawRequest(buffer);
    
    HttpRequest req = parseRequest(rawRequest);
    std::cout << "Method: " << req.method << "\n";
    std::cout << "Path: " << req.path << "\n";
    
    std::string response = handleRequest(req);
    write(client_fd, response.c_str(), response.size());
    close(client_fd);
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "Failed to create socket\n";
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Bind failed\n";
        return 1;
    }

    if (listen(server_fd, 10) < 0) {
        std::cerr << "Listen failed\n";
        return 1;
    }

    std::cout << "Server listening on port 8080...\n";

    while (true) {
        int client_fd = accept(server_fd, nullptr, nullptr);
        if (client_fd < 0) {
            std::cerr << "Accept failed\n";
            continue;
        }
        handleClient(client_fd);
    }

    close(server_fd);
    return 0;
}
