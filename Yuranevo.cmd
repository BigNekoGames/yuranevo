@echo off
setlocal
cd /d "%~dp0"
if not exist "build\lac.exe" call build.cmd
if not exist "build\lac.exe" goto :error
where py >nul 2>nul
if errorlevel 1 (
  python -B studio\studio.py
) else (
  py -3 -B studio\studio.py
)
if not errorlevel 1 exit /b 0
:error
echo Yuranevo needs a built lac.exe and Python 3.10 or newer. See README.md.
pause
exit /b 1
