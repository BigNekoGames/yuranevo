@echo off
setlocal
cd /d "%~dp0"
if not exist "build\lac.exe" (
  echo Missing build\lac.exe. Extract the Windows x64 release ZIP and open Yuranevo.cmd there. 1>&2
  echo https://github.com/BigNekoGames/yuranevo/releases/latest 1>&2
  pause
  exit /b 1
)
where py >nul 2>nul
if errorlevel 1 (
  python -B studio\studio.py
) else (
  py -3 -B studio\studio.py
)
if not errorlevel 1 exit /b 0
echo Could not start Yuranevo. Check Python 3.10 or newer and see README.md. 1>&2
pause
exit /b 1
