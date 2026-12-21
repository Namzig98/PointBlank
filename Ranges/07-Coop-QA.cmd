@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Test-Coop.ps1" -Rounds 3
if errorlevel 1 goto fail
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Test-Coop.ps1" -Profile Impaired
if errorlevel 1 goto fail
echo Four-player checks passed.
pause
exit /b 0
:fail
echo Four-player checks failed. See Saved\Logs.
pause
exit /b 1
