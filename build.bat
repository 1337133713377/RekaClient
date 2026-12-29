@echo off
rem Builds build\Rekaclient.exe
rem Needs Git and Visual Studio 2022 (or its Build Tools) with "Desktop development with C++".
rem The arguments go to CMake, for example: build.bat -DCMAKE_BUILD_TYPE=Debug
setlocal
cd /d "%~dp0"

where git >nul 2>nul
if errorlevel 1 (
    echo Git was not found. Get it from https://git-scm.com
    goto :failed
)

set "VS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (
    echo Visual Studio with "Desktop development with C++" was not found.
    echo Get it from https://visualstudio.microsoft.com/downloads/
    goto :failed
)

rem vcvarsall.bat looks for vswhere.exe too
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul
if errorlevel 1 goto :failed
set "VS_CMAKE=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%VS_CMAKE%\CMake\bin;%VS_CMAKE%\Ninja;%PATH%"

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release %*
if errorlevel 1 goto :failed
cmake --build build
if errorlevel 1 goto :failed

echo.
echo Done: %~dp0build\Rekaclient.exe
if not defined CI pause
exit /b 0

:failed
echo.
echo The build failed.
if not defined CI pause
exit /b 1
