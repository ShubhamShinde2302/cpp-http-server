#pragma once
#include "http.hpp"
#include <memory>
#include <sqlite3.h>
#ifdef _WIN32
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif
using Row = vector<string>;
class Database {
    sqlite3 *db = nullptr;

public:
    Database() {
        if (sqlite3_open("ledger.db", &db) != SQLITE_OK) {
            sqlite3_close(db);
            throw runtime_error("Cannot open ledger.db");
        }
        sqlite3_busy_timeout(db, 5000);
        try {
            run("PRAGMA foreign_keys=ON");
        } catch (...) {
            sqlite3_close(db);
            throw;
        }
    }
    ~Database() { sqlite3_close(db); }
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;
    // Queries must return zero or one row. Finish RETURNING statements before reporting success.
    Row run(const char *sql, Row params = {}) {
        sqlite3_stmt *raw = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK)
            throw runtime_error(sqlite3_errmsg(db));
        unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> stmt(raw, sqlite3_finalize);
        int i = 0;
        for (auto &p : params)
            if (sqlite3_bind_text(raw, ++i, p.data(), int(p.size()), SQLITE_TRANSIENT) != SQLITE_OK)
                throw runtime_error("Parameter error");
        int rc = sqlite3_step(raw);
        if (rc == SQLITE_DONE)
            return {};
        if (rc != SQLITE_ROW)
            throw runtime_error(sqlite3_errmsg(db));
        Row row;
        for (i = 0; i < sqlite3_column_count(raw); i++) {
            auto s = sqlite3_column_text(raw, i);
            row.emplace_back(s ? (const char *)s : "", sqlite3_column_bytes(raw, i));
        }
        if (sqlite3_step(raw) != SQLITE_DONE)
            throw runtime_error(sqlite3_errmsg(db));
        return row;
    }
    void setup() {
        run("PRAGMA journal_mode=WAL");
        run("CREATE TABLE IF NOT EXISTS users(id INTEGER PRIMARY KEY,email TEXT UNIQUE,salt "
            "TEXT,digest TEXT)");
        run("CREATE TABLE IF NOT EXISTS sessions(token TEXT PRIMARY KEY,owner INTEGER REFERENCES "
            "users(id),expires INTEGER)");
        run("CREATE TABLE IF NOT EXISTS entries(id INTEGER PRIMARY KEY AUTOINCREMENT,owner INTEGER "
            "REFERENCES users(id),day TEXT,kind TEXT,category TEXT,title TEXT,amount INTEGER "
            "CHECK(amount>0))");
        run("CREATE INDEX IF NOT EXISTS by_owner ON entries(owner,day)");
        run("CREATE TABLE IF NOT EXISTS budgets(owner INTEGER REFERENCES users(id),month "
            "TEXT,amount INTEGER CHECK(amount>=0),PRIMARY KEY(owner,month))");
    }
};
