# C++ HTTP server | Mintline

Mintline is a local personal expense tracker served by a multithreaded C++20 HTTP server. The same TCP listener serves the React dashboard and handles the JSON API. SQLite keeps accounts, sessions, transactions and monthly budgets on your computer.

Create an account, choose a month and set a budget. Add income and expenses or load seven sample entries into an empty month. Search the transaction list, edit a record and check how it changes the category chart and remaining budget.

## Run on Windows

Install MSYS2 in `C:\msys64`. In its UCRT64 shell, install the compiler and SQLite development files.

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sqlite3
```

From the repository root in PowerShell, run the following commands.

```powershell
.\build.bat
.\Start.bat
```

The launcher builds the executable on first use. Run `build.bat` again after changing the backend. If port 8080 is busy, run `.\Ledger.exe 8081` and open [port 8081](http://127.0.0.1:8081).

## Build on Linux

Use a C++20 compiler and SQLite 3.38 or newer with JSON support. On Ubuntu 24.04, run the following from the repository root.

```sh
sudo apt install g++ make libsqlite3-dev libssl-dev python3
make
./Ledger 8080
```

Open [Mintline](http://127.0.0.1:8080) and leave the terminal running. Press Ctrl+C to stop the server. Launch from the repository root so the server can find `public/` and reopen the same `ledger.db`.

## How a request travels

1. In `server.cpp`, `listenLocal` creates the TCP socket, binds to loopback and accepts connections. The original `/hello` and `/about` routes are still available.
2. The pool in `thread_pool.h` runs eight workers. When 128 connections are already queued, the listener closes additional connections.
3. In `http.hpp`, a worker reads the headers and the body indicated by Content-Length, even when TCP splits them across reads. It checks the host, origin and size limits, then calls `route`.
4. The router serves a fixed list of assets or calls SQLite through `database.hpp`. A session identifies the owner for each ledger query. The server sends one response and closes the socket.
5. React refreshes the dashboard after each change. The API returns the entire account history, so switching months and filtering happen in the browser.

## API

Send JSON with `Content-Type: application/json` on POST, PUT and DELETE. Keep the session cookie returned by registration or login.

| Method | Path | Purpose |
| --- | --- | --- |
| GET | `/api/health` | Check that the listener responds |
| POST | `/api/register`, `/api/login` | Submit email and password to start a session |
| GET | `/api/session` | Read the current account email |
| POST | `/api/logout` | Send `{}` to end the session |
| GET | `/api/dashboard` | Read the account's entries and monthly budgets |
| POST | `/api/entries` | Insert a transaction |
| PUT, DELETE | `/api/entries/{id}` | Replace a transaction or remove it |
| PUT | `/api/budget` | Set a limit such as `{"month":"2026-12","amount":3000000}` |

Amounts are integer paise. This example records a 125.50 rupee expense. Use a positive amount for transactions and zero to clear a budget.

```json
{"day":"2026-12-10","title":"Lunch","category":"Food","kind":"expense","amount":12550}
```

## Development

The browser loads React and React DOM from `public/`. No frontend server or Node installation is needed to run Mintline. After editing `app.jsx`, regenerate the browser script with Node and npm installed.

```sh
npx esbuild@0.25.12 app.jsx --outfile=public/app.js
```

On Windows use `npx.cmd` if PowerShell blocks the npm script. The React license files are included at the repository root.

After building, run `python test.py` on Windows or `make test` on Linux. The tests use a temporary directory and a separate database. They cover static files, session handling, invalid transactions, account isolation, concurrent writes and persistence across a restart.

## Scope

This is a local application. The server uses plain HTTP, a restricted HTTP/1.1 parser and one request per connection. It does not support chunked uploads. Passwords use salted PBKDF2-HMAC-SHA256. Session cookies are HttpOnly and SameSite=Strict and expire after 24 hours. The database contains private financial data and live session tokens in an unencrypted file. Keep it and its sidecar files private. Use sample data for demonstrations.
