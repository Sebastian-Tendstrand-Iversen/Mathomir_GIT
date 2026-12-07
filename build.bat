@echo off
rem Builds build\Mathomir.exe. Needs Visual Studio (or Build Tools) with C++ and MFC.
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1

set "OUT=%~dp0build"
if not exist "%OUT%" mkdir "%OUT%"
del /q "%OUT%\*.obj" 2>nul
cd /d "%~dp0Mathomir"

set CFLAGS=/nologo /c /O2 /MT /EHsc /W0 /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D _CRT_SECURE_NO_WARNINGS /Fp"%OUT%\stdafx.pch" /Fo"%OUT%\\"

rc /nologo /l 0x409 /d NDEBUG /fo "%OUT%\Mathomir.res" Mathomir.rc || exit /b 1
cl %CFLAGS% /Yc"stdafx.h" stdafx.cpp || exit /b 1
for %%f in (*.cpp) do if /i not "%%f"=="stdafx.cpp" cl %CFLAGS% /Yu"stdafx.h" "%%f" || exit /b 1
link /nologo /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /OUT:"%OUT%\Mathomir.exe" "%OUT%\*.obj" "%OUT%\Mathomir.res" || exit /b 1

copy /y Example.mom "%OUT%" >nul
copy /y FirstRun_.mom "%OUT%" >nul
echo Built %OUT%\Mathomir.exe
