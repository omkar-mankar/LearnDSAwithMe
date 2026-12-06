@echo off
title LearnDSAwithME - Full-Stack Launcher
echo ===================================================
echo   Starting LearnDSAwithME (C11 Engine + React UI)
echo ===================================================
echo.

if not exist "%~dp0c_engine\bin\co1_stack_queue.exe" (
  echo Compiling C11 engine binaries...
  call "%~dp0c_engine\build.bat"
)

echo Launching Backend API Bridge on http://localhost:3001 ...
start "LearnDSAwithME API (Port 3001)" cmd /k "cd /d "%~dp0server" && npm start"

timeout /t 2 /nobreak >nul

echo Launching Frontend Vite Studio on http://localhost:5173 ...
start "LearnDSAwithME UI (Port 5173)" cmd /k "cd /d "%~dp0frontend" && npm run dev"

echo.
echo Both servers started! Open http://localhost:5173 in your browser.
