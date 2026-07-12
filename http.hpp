#pragma once
#include "platform.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>
#include <vector>
using namespace std;
struct HttpRequest {
    string method, path, body;
    map<string, string> headers;
};
struct Response {
    int status;
    string body, type = "application/json", extra = "";
};
void require(bool ok, int code = 400, string message = "Invalid request") {
    if (!ok)
        throw Response{code, "{\"error\":\"" + message + "\"}"};
}
string lower(string s) {
    for (char &c : s)
        c = tolower((unsigned char)c);
    return s;
}
HttpRequest parseRequest(SOCKET client, int port) {
    // TCP reads can split a header or include part of the body.
    string raw;
    auto readMore = [&]() {
        char buffer[4096];
        int n = recv(client, buffer, sizeof(buffer), 0);
        require(n > 0);
        raw.append(buffer, n);
    };
    size_t end;
    while ((end = raw.find("\r\n\r\n")) == string::npos) {
        require(raw.size() < 16384, 413);
        readMore();
    }
    require(end <= 16384);
    istringstream input(raw.substr(0, end));
    HttpRequest r;
    string line, version, extra;
    getline(input, line);
    istringstream first(line);
    require((first >> r.method >> r.path >> version) && version == "HTTP/1.1" && !(first >> extra));
    while (getline(input, line)) {
        if (line.ends_with('\r'))
            line.pop_back();
        auto pos = line.find(':');
        require(pos != string::npos && pos > 0);
        string key = lower(line.substr(0, pos)), value = line.substr(pos + 1);
        require(key.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == string::npos);
        value.erase(0, value.find_first_not_of(" \t"));
        require(r.headers.emplace(key, value).second);
    }
    auto &h = r.headers;
    string host = h["host"];
    require(host == "127.0.0.1:" + to_string(port) || host == "localhost:" + to_string(port), 403);
    require(!h.count("origin") || h["origin"] == "http://" + host, 403);
    require(!h.count("transfer-encoding"));
    size_t length = 0;
    if (h.count("content-length")) {
        require(!h["content-length"].empty());
        for (char c : h["content-length"]) {
            require(c >= '0' && c <= '9');
            length = length * 10 + c - '0';
            require(length <= 65536, 413, "Body too large");
        }
    }
    // This server deliberately closes the connection after one response.
    while (raw.size() < end + 4 + length)
        readMore();
    r.body = raw.substr(end + 4, length);
    r.path = r.path.substr(0, r.path.find('?'));
    require(r.path.starts_with('/') && all_of(r.path.begin(), r.path.end(),
                                              [](unsigned char c) { return c >= 33 && c < 127; }));
    if (r.method != "GET")
        require(lower(h["content-type"]).substr(0, h["content-type"].find(';')) ==
                    "application/json",
                415, "Expected JSON");
    return r;
}
Response route(HttpRequest &);
void handleClient(SOCKET client, int port) {
    setTimeouts(client);
    HttpRequest r;
    Response result{500, R"({"error":"Internal server error"})"};
    try {
        r = parseRequest(client, port);
        result = route(r);
    } catch (const Response &e) {
        result = e;
    } catch (const exception &e) {
        cerr << e.what() << endl;
    }
    static const map<int, string> reasons = {{200, "OK"},
                                             {201, "Created"},
                                             {400, "Bad Request"},
                                             {401, "Unauthorized"},
                                             {403, "Forbidden"},
                                             {404, "Not Found"},
                                             {405, "Method Not Allowed"},
                                             {409, "Conflict"},
                                             {413, "Content Too Large"},
                                             {415, "Unsupported Media Type"},
                                             {500, "Internal Server Error"}};
    string data =
        "HTTP/1.1 " + to_string(result.status) + " " + reasons.at(result.status) +
        "\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\n"
        "Content-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; "
        "frame-ancestors 'none'; object-src 'none'\r\n" +
        result.extra + "Content-Type: " + result.type +
        "\r\nContent-Length: " + to_string(result.body.size()) + "\r\n\r\n" + result.body;
    // A successful send may consume only part of the response.
    for (size_t i = 0; i < data.size();) {
        int n = send(client, data.data() + i, int(min<size_t>(data.size() - i, 65536)), 0);
        if (n <= 0)
            break;
        i += n;
    }
    closesocket(client);
    static mutex logLock;
    lock_guard lock(logLock);
    cout << this_thread::get_id() << " " << r.method << " " << r.path.substr(0, 100) << " "
         << result.status << endl;
}
