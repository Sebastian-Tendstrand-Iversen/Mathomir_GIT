@echo off
rem Builds and runs the unit tests in build\tests.
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul 2>&1 || exit /b 1

set "OUT=%~dp0..\build\tests"
if not exist "%OUT%" mkdir "%OUT%"
cd /d "%OUT%"
cl /nologo /EHsc /W3 /D _CRT_SECURE_NO_WARNINGS /Fe:test_filesafety.exe "%~dp0test_filesafety.cpp" || exit /b 1
.\test_filesafety.exe
