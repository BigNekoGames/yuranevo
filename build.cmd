@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>nul
if errorlevel 1 (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do if not defined VSTOOLS if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" set "VSTOOLS=%%i"
  if not defined VSTOOLS goto :missing
)
if defined VSTOOLS call "%VSTOOLS%\VC\Auxiliary\Build\vcvars64.bat" >nul
where cl >nul 2>nul || goto :missing
if not exist build mkdir build
pushd build || exit /b 1
cl /nologo /MP3 /std:c++17 /permissive- /Zc:__cplusplus /utf-8 /O2 /fp:precise /EHsc /W4 /MT /DNOMINMAX /DWIN32_LEAN_AND_MEAN ..\src\*.cpp /Fe:lac.exe /link /INCREMENTAL:NO /OPT:REF /OPT:ICF
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
:missing
echo Install the MSVC C++ x64 build tools, or run in a developer prompt. 1>&2
exit /b 1
