@echo off
setlocal EnableExtensions
cd /d "%~dp0"

rem CMake chooses the default Visual Studio generator available on your machine.
rem Run "build.bat x86" if you need Win32 instead of x64.
set "ARCH=x64"
set "PLATFORM=x64"
if /I "%~1"=="x86" (
    set "ARCH=x86"
    set "PLATFORM=Win32"
)

where cmake >nul 2>&1
if errorlevel 1 (
    echo ERROR: CMake is required. Alternatively open Basic.slnx in Visual Studio.
    exit /b 1
)
cmake -S . -B "build-%ARCH%" -A "%PLATFORM%"
if errorlevel 1 exit /b 1
cmake --build "build-%ARCH%" --config Release --parallel
if errorlevel 1 exit /b 1

echo Built: build-%ARCH%\Release\GraphicsHook.dll
endlocal
