@echo off
cd /d "%~dp0"
if not exist Ledger.exe call build.bat
if not exist Ledger.exe goto failed
start "" "http://127.0.0.1:8080"
Ledger.exe 8080
:failed
pause
