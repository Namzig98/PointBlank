@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Test-Coop.ps1" -Benchmark -RenderHost -ClientFPS 240
exit /b %errorlevel%
