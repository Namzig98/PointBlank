@echo off
setlocal
rem Start three local players after the Range 07 host is ready.
for /L %%i in (1,1,3) do (
    call "%~dp0..\Play.cmd" 127.0.0.1:7777 -log=LocalCrew%%i.log -nosound -ExecCmds="t.MaxFPS 30"
    timeout /t 3 /nobreak >nul
)
