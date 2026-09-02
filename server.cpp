#include "database.hpp"
#include "http.hpp"
#include "thread_pool.h"
#include <chrono>

Response route(HttpRequest &r) {
    static const map<string, string> files = {{"/index.html", "text/html; charset=utf-8"},
                                              {"/app.js", "text/javascript"},
                                              {"/react.js", "text/javascript"},
                                              {"/react-dom.js", "text/javascript"},
                                              {"/style.css", "text/css"}};
    string path = r.path == "/" ? "/index.html" : r.path;
    auto method = r.method;
    if (method == "GET" && path == "/hello")
        return {200, "Welcome to my server!", "text/plain"};
    if (method == "GET" && path == "/about")
        return {200, "This is a C++ HTTP server.", "text/plain"};
    if (files.count(path)) {
        require(method == "GET", 405);
        ifstream in("public" + path, ios::binary);
        require(in.good(), 404, "Asset missing");
        return {200, string(istreambuf_iterator<char>(in), {}), files.at(path)};
    }
    if (path == "/api/health" && method == "GET")
        return {200, R"({"status":"ok"})"};
    require(path.starts_with("/api/"), 404, "Not found");
    Database db;
    if (method == "POST" || method == "PUT") {
        require(r.body.find('\0') == string::npos &&
                    db.run("SELECT json_valid(?)", {r.body})[0] == "1" &&
                    db.run("SELECT json_type(?)", {r.body})[0] == "object",
                400, "Invalid JSON");
    }
    if (path == "/api/register" || path == "/api/login") {
        require(method == "POST", 405);
        return authenticate(db, r);
    }
    string token = getToken(r.headers["cookie"]);
    if (path == "/api/logout" && method == "POST") {
        db.run("DELETE FROM sessions WHERE token=?", {token});
        return {200, "{}", "application/json",
                "Set-Cookie: sid=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict\r\n"};
    }
    auto user = db.run("SELECT owner,email FROM sessions JOIN users ON users.id=owner WHERE "
                       "token=? AND expires>unixepoch()",
                       {token});
    require(!user.empty(), 401, "Please sign in");
    if (path == "/api/session" && method == "GET")
        return {200, db.run("SELECT json_object('email',?)", {user[1]})[0]};
    throw Response{404, R"({"error":"Not found"})"};
}

void listenLocal(int port) {
    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_fd == INVALID_SOCKET)
        throw runtime_error("Cannot create TCP socket");
#ifndef _WIN32
    int reuse = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);
#endif
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    if (bind(server_fd, reinterpret_cast<sockaddr *>(&address), sizeof address) ||
        listen(server_fd, 128)) {
        closesocket(server_fd);
        throw runtime_error("Cannot listen on this port");
    }
    ThreadPool pool(8, 128);
    cout << "Open http://127.0.0.1:" << port << "  |  Ctrl+C to stop" << endl;
    while (true) {
        SOCKET client_fd = accept(server_fd, nullptr, nullptr);
        if (client_fd == INVALID_SOCKET)
            continue;
        if (!pool.enqueue([client_fd, port]() { handleClient(client_fd, port); }))
            closesocket(client_fd);
    }
}

int main(int argc, char **argv) {
    try {
        SocketInitializer init;
        int port = argc > 1 ? stoi(argv[1]) : 8080;
        if (port < 1 || port > 65535)
            throw runtime_error("Invalid port");
        Database().setup();
        listenLocal(port);
    } catch (const exception &e) {
        cerr << e.what() << endl;
        return 1;
    }
}
