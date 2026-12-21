@echo off
setlocal
set "host=%~1"
if not defined host set /p "host=Host IP (Enter for this PC): "
if not defined host set "host=127.0.0.1"
powershell.exe -NoProfile -Command "if ($env:host -notmatch '^[0-9]{1,3}(\.[0-9]{1,3}){3}$' -or !($env:host -as [ipaddress])) { exit 1 }"
if errorlevel 1 (
    echo Please enter an IPv4 address.
    pause
    exit /b 1
)
call "%~dp0..\Play.cmd" "%host%:7777" -log=CoopClient-%RANDOM%.log
