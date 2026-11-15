#include "database.hpp"
#include "http.hpp"
#include "thread_pool.h"
#include <chrono>

bool validDay(string s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-' ||
        s.find_first_not_of("0123456789-") != string::npos || count(s.begin(), s.end(), '-') != 2)
        return false;
    using namespace chrono;
    return s.substr(0, 4) >= "1000" &&
           year_month_day{year(stoi(s)), month(stoi(s.substr(5))), day(stoi(s.substr(8)))}.ok();
}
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
    require(token.size() == 64 && token.find_first_not_of("0123456789abcdef") == string::npos,
            401, "Please sign in");
    auto user = db.run("SELECT owner,email FROM sessions JOIN users ON users.id=owner WHERE "
                       "token=? AND expires>unixepoch()",
                       {token});
    require(!user.empty(), 401, "Please sign in");
    if (path == "/api/session" && method == "GET")
        return {200, db.run("SELECT json_object('email',?)", {user[1]})[0]};
    // Scope every ledger query to the authenticated owner.
    string owner = user[0];
    if (path == "/api/dashboard") {
        require(method == "GET", 405);
        auto row = db.run(R"SQL(
            SELECT json_object('email',?2,'entries',
              (SELECT json_group_array(json_object('id',id,'day',day,'title',title,
                 'category',category,'kind',kind,'amount',amount))
               FROM (SELECT * FROM entries WHERE owner=?1 ORDER BY day DESC,id DESC)),
              'budgets',(SELECT json_group_object(month,amount) FROM budgets WHERE owner=?1))
        )SQL",
                          {owner, user[1]});
        return {200, row[0]};
    }
    bool create = path == "/api/entries";
    bool budget = path == "/api/budget";
    string id;
    if (path.starts_with("/api/entries/")) {
        id = path.substr(13);
        require(!id.empty() && id.size() < 19 && id.find_first_not_of("0123456789") == string::npos,
                404, "Unknown entry");
        if (method == "DELETE") {
            require(!db.run("DELETE FROM entries WHERE owner=? AND id=? RETURNING id", {owner, id})
                         .empty(),
                    404, "Unknown entry");
            return {200, "{}"};
        }
    } else
        require(create || budget, 404, "Not found");
    require(method == (create ? "POST" : "PUT"), 405);
    auto f = db.run(R"SQL(SELECT ?1->>'day',?1->>'kind',?1->>'category',trim(?1->>'title'),
        ?1->>'amount',?1->>'month',json_type(?1,'$.amount')='integer' AND
        (?1->>'amount') BETWEEN 0 AND 99999999999,json_type(?1,'$.title'))SQL",
                    {r.body});
    auto day = f[0], kind = f[1], category = f[2], title = f[3], amount = f[4];
    require(f[6] == "1", 400, "Invalid amount in paise");
    if (budget) {
        require(validDay(f[5] + "-01"), 400, "Invalid month");
        db.run("INSERT INTO budgets VALUES(?,?,?) ON CONFLICT(owner,month) DO UPDATE SET "
               "amount=excluded.amount",
               {owner, f[5], amount});
        return {200, "{}"};
    }
    require(validDay(day) && amount != "0" && f[7] == "text" && !title.empty() &&
                title.size() <= 300 && (kind == "income" || kind == "expense") &&
                !category.empty() && category.size() <= 60,
            400, "Check date, description, category and amount");
    static const vector<string> expenses = {"Food",   "Housing", "Transport", "Shopping", "Bills",
                                            "Health", "Leisure", "Education", "Other"};
    static const vector<string> income = {"Salary", "Freelance", "Interest", "Gift", "Other"};
    const auto &valid = kind == "income" ? income : expenses;
    require(find(valid.begin(), valid.end(), category) != valid.end(), 400, "Unknown category");
    if (create) {
        id = db.run("INSERT INTO entries(owner,day,kind,category,title,amount) VALUES(?,?,?,?,?,?) "
                    "RETURNING id",
                    {owner, day, kind, category, title, amount})[0];
    } else {
        require(!db.run("UPDATE entries SET day=?,kind=?,category=?,title=?,amount=? WHERE owner=? "
                        "AND id=? RETURNING id",
                        {day, kind, category, title, amount, owner, id})
                     .empty(),
                404, "Unknown entry");
    }
    return {create ? 201 : 200, "{\"id\":" + id + "}"};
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
