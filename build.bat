@echo off
cd /d "%~dp0"
if exist C:\msys64\ucrt64\bin\g++.exe set "PATH=C:\msys64\ucrt64\bin;%PATH%"
g++ -std=c++20 -O2 -static -s server.cpp -o Ledger.exe -lsqlite3 -lws2_32 -lbcrypt
exit /b %errorlevel%
