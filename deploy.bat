@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0deploy.ps1" %*
exit /b %ERRORLEVEL%
