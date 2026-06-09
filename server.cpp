#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <cstring>
#include <thread>         // std::thread
#include <fstream>        // std::ifstream (reading files)
#include <sstream>        // std::stringstream (building file contents)
#include <unistd.h>       // close()
#include <sys/socket.h>   // socket(), bind(), listen(), accept()
#include <netinet/in.h>   // sockaddr_in
#include "thread_pool.h"  // our ThreadPool class

// ---------- Data structure to hold a parsed request ----------
struct HttpRequest {
    std::string method;   // "GET"
    std::string path;     // "/"
    std::string version;  // "HTTP/1.1"
    std::map<std::string, std::string> headers;
    std::string body;     // empty for now, handled later
};

// ---------- Helper: split a string by a delimiter ----------
std::vector<std::string> split(const std::string& str, const std::string& delimiter) {
    std::vector<std::string> tokens;
    size_t start = 0;
    size_t end = str.find(delimiter);

    while (end != std::string::npos) {
        tokens.push_back(str.substr(start, end - start));
        start = end + delimiter.length();
        end = str.find(delimiter, start);
    }
    tokens.push_back(str.substr(start)); // last piece

    return tokens;
}

// ---------- Parse the raw request text into an HttpRequest ----------
HttpRequest parseRequest(const std::string& rawRequest) {
    HttpRequest req;

    // Split into lines
    std::vector<std::string> lines = split(rawRequest, "\r\n");

    if (lines.empty()) {
        return req; // malformed/empty request, return blank struct
    }

    // Parse request line: "GET / HTTP/1.1"
    std::vector<std::string> requestLineParts = split(lines[0], " ");
    if (requestLineParts.size() >= 3) {
        req.method = requestLineParts[0];
        req.path = requestLineParts[1];
        req.version = requestLineParts[2];
    }

    // Parse headers until we hit an empty line
    size_t i = 1;
    while (i < lines.size() && !lines[i].empty()) {
        size_t colonPos = lines[i].find(": ");
        if (colonPos != std::string::npos) {
            std::string key = lines[i].substr(0, colonPos);
            std::string value = lines[i].substr(colonPos + 2); // skip ": "
            req.headers[key] = value;
        }
        i++;
    }

    // Body parsing comes in a later step

    return req;
}

// ---------- Build a response string from status/type/body ----------
std::string buildResponse(const std::string& status, const std::string& contentType, const std::string& body) {
    return "HTTP/1.1 " + status + "\r\n"
           "Content-Type: " + contentType + "\r\n"
           "Content-Length: " + std::to_string(body.size()) + "\r\n"
           "\r\n" +
           body;
}

// ---------- Look up the Content-Type based on file extension ----------
std::string getMimeType(const std::string& path) {
    // Find the last "." to get the extension
    size_t dotPos = path.find_last_of('.');
    if (dotPos == std::string::npos) {
        return "application/octet-stream"; // unknown/binary fallback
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

    return "application/octet-stream"; // default for anything we don't recognize
}

// ---------- Try to read a static file from the "public" folder ----------
// Returns true and fills `outContent`/`outMimeType` if found, false if not.
bool serveStaticFile(const std::string& requestPath, std::string& outContent, std::string& outMimeType) {
    // Map "/" to "/index.html"
    std::string path = requestPath;
    if (path == "/") {
        path = "/index.html";
    }

    // Prevent ".." path traversal (e.g. someone requesting /../../etc/passwd)
    if (path.find("..") != std::string::npos) {
        return false;
    }

    std::string fullPath = "public" + path; // relative to where the server runs

    std::ifstream file(fullPath, std::ios::binary);
    if (!file.is_open()) {
        return false; // file doesn't exist
    }

    std::stringstream buffer;
    buffer << file.rdbuf(); // read the ENTIRE file into buffer
    outContent = buffer.str();
    outMimeType = getMimeType(fullPath);

    return true;
}


// ---------- Routing: decide what response to send based on method/path ----------
std::string handleRequest(const HttpRequest& req) {
    if (req.method == "GET" && req.path == "/hello") {
        return buildResponse("200 OK", "text/plain", "Welcome to my server!");
    }

    if (req.method == "GET" && req.path == "/about") {
        return buildResponse("200 OK", "text/plain", "This is a C++ HTTP server.");
    }

    // Try serving a static file for anything else (GET requests only)
    if (req.method == "GET") {
        std::string content, mimeType;
        if (serveStaticFile(req.path, content, mimeType)) {
            return buildResponse("200 OK", mimeType, content);
        }
    }

    // No route matched, no static file found
    return buildResponse("404 Not Found", "text/plain", "404 - Page not found");
}

// ---------- Handle a single client connection (runs on its own thread) ----------
void handleClient(int client_fd) {
    // Read the raw request
    char buffer[4096] = {0};
    read(client_fd, buffer, sizeof(buffer) - 1);

    std::string rawRequest(buffer);

    std::cout << "----- Raw request received -----\n";
    std::cout << rawRequest << "\n";
    std::cout << "---------------------------------\n";

    // Parse it
    HttpRequest req = parseRequest(rawRequest);

    // Print the parsed result
    std::cout << "----- Parsed request -----\n";
    std::cout << "Method: " << req.method << "\n";
    std::cout << "Path: " << req.path << "\n";
    std::cout << "Version: " << req.version << "\n";
    std::cout << "Headers:\n";
    for (const auto& header : req.headers) {
        std::cout << "  " << header.first << " = " << header.second << "\n";
    }
    std::cout << "---------------------------\n";

    // Decide the response using routing logic
    std::string response = handleRequest(req);

    // Send it back to the client
    write(client_fd, response.c_str(), response.size());

    // Cleanup — only this client's socket, NOT the server socket
    close(client_fd);
}

int main() {
    // 1. Create a socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "Failed to create socket\n";
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 2. Define the address to bind to
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);

    // 3. Bind
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Bind failed\n";
        return 1;
    }

    // 4. Listen
    if (listen(server_fd, 10) < 0) {
        std::cerr << "Listen failed\n";
        return 1;
    }

    std::cout << "Server listening on port 8080...\n";

    // Create a thread pool with 4 worker threads (adjust based on your CPU cores)
    ThreadPool pool(4);

    // 5. Loop forever: accept clients and hand each one to the thread pool
    while (true) {
        int client_fd = accept(server_fd, nullptr, nullptr);
        if (client_fd < 0) {
            std::cerr << "Accept failed\n";
            continue; // don't crash the whole server over one bad accept
        }

        std::cout << "Client connected!\n";

        // Hand this client off to the pool instead of spawning a new thread
        pool.enqueue([client_fd]() {
            handleClient(client_fd);
        });
    }

    // Note: we never reach here since the loop runs forever.
    // server_fd would be closed here in a version with a shutdown mechanism.
    close(server_fd);

    return 0;
}
