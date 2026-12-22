@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Ranges\GuardLab.ps1" %*
if errorlevel 1 pause
