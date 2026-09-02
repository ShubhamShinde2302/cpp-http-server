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
string hexBytes(unsigned char *bytes, int n) {
    string out;
    for (int i = 0; i < n; i++) {
        const char *digits = "0123456789abcdef";
        out += digits[bytes[i] >> 4];
        out += digits[bytes[i] & 15];
    }
    return out;
}
string randomKey() {
    unsigned char data[32];
#ifdef _WIN32
    if (BCryptGenRandom(nullptr, data, sizeof data, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
#else
    if (RAND_bytes(data, sizeof data) != 1)
#endif
        throw runtime_error("Random generator failed");
    return hexBytes(data, 32);
}
string hashPassword(string password, string salt) {
    unsigned char digest[32];
#ifdef _WIN32
    BCRYPT_ALG_HANDLE alg;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr,
                                    BCRYPT_ALG_HANDLE_HMAC_FLAG) < 0)
        throw runtime_error("Hash initialization failed");
    auto result =
        BCryptDeriveKeyPBKDF2(alg, (PUCHAR)password.data(), password.size(), (PUCHAR)salt.data(),
                              salt.size(), 600000, digest, sizeof digest, 0);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (result < 0)
        throw runtime_error("Hash failed");
#else
    if (PKCS5_PBKDF2_HMAC(password.data(), int(password.size()),
                          reinterpret_cast<const unsigned char *>(salt.data()), int(salt.size()),
                          600000, EVP_sha256(), sizeof digest, digest) != 1)
        throw runtime_error("Hash failed");
#endif
    return hexBytes(digest, 32);
}
string getToken(string cookies) {
    istringstream input(cookies);
    string item;
    while (getline(input, item, ';')) {
        item.erase(0, item.find_first_not_of(" "));
        if (item.starts_with("sid="))
            return item.substr(4);
    }
    return "";
}
Response authenticate(Database &db, HttpRequest &r) {
    auto fields = db.run("SELECT "
                         "lower(trim(?1->>'email')),?1->>'password',json_type(?1,'$.email'),json_"
                         "type(?1,'$.password')",
                         {r.body});
    auto email = fields[0], password = fields[1];
    require(fields[2] == "text" && fields[3] == "text" && email.size() <= 254 &&
                email.find('@') > 0 && email.find('@') < email.size() - 1 &&
                email.find(' ') == string::npos && password.size() >= 8 && password.size() <= 256,
            400, "Enter a valid email and a password of 8 to 256 bytes");
    string id;
    bool signup = r.path == "/api/register";
    if (signup) {
        string salt = randomKey();
        auto row = db.run("INSERT INTO users(email,salt,digest) VALUES(?,?,?) ON CONFLICT DO "
                          "NOTHING RETURNING id",
                          {email, salt, hashPassword(password, salt)});
        require(!row.empty(), 409, "Email already registered");
        id = row[0];
    } else {
        auto user = db.run("SELECT id,salt,digest FROM users WHERE email=?", {email});
        string digest = hashPassword(password, user.empty() ? randomKey() : user[1]);
        require(!user.empty() && digest == user[2], 401, "Incorrect email or password");
        id = user[0];
    }
    string token = randomKey();
    db.run("DELETE FROM sessions WHERE expires<=unixepoch() OR token=?",
           {getToken(r.headers["cookie"])});
    db.run("INSERT INTO sessions VALUES(?,?,unixepoch()+86400)", {token, id});
    return {signup ? 201 : 200, "{}", "application/json",
            "Set-Cookie: sid=" + token + "; HttpOnly; SameSite=Strict; Path=/; Max-Age=86400\r\n"};
}
