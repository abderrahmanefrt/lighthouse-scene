@echo off
rem Compile avec MinGW-w64 puis lance la scene depuis la racine du projet
cd /d "%~dp0"
set "WINLIBS=%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
if exist "%WINLIBS%" set "PATH=%WINLIBS%;%PATH%"

cmake -S . -B build -G "MinGW Makefiles" || exit /b 1
cmake --build build || exit /b 1
build\scene.exe
