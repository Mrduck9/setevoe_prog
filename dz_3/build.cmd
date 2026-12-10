@echo off
setlocal enabledelayedexpansion

rem ============================================================
rem  Build script for project dz_3 (support ticket system)
rem
rem  Compiler is auto-detected: first g++ from PATH, then the
rem  usual MinGW-w64 install locations. If your compiler is
rem  somewhere else, just set CXX manually below.
rem ============================================================

set CXX=
where g++ >nul 2>&1 && set CXX=g++
if not defined CXX (
    for %%D in (
        "C:\msys64\mingw64\bin\g++.exe"
        "C:\msys64\ucrt64\bin\g++.exe"
        "C:\mingw64\bin\g++.exe"
        "C:\MinGW\bin\g++.exe"
        "C:\Program Files\mingw64\bin\g++.exe"
    ) do if not defined CXX if exist %%D set CXX=%%~D
)

if not defined CXX (
    echo [ERROR] g++ not found.
    echo Install MinGW-w64 or MSYS2, or edit CXX in build.cmd
    exit /b 1
)

rem g++ needs its own folder on PATH: without it the compiler cannot
rem find its own helper programs (cc1plus) and the build fails silently.
for %%P in ("%CXX%") do set COMPILER_DIR=%%~dpP
set PATH=%COMPILER_DIR%;%PATH%

echo Using compiler: %CXX%

if not exist bin mkdir bin

set FLAGS=-std=c++20 -g -O0 -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -static -static-libgcc -static-libstdc++ -Iinclude

echo [1/2] server.exe ...
"%CXX%" %FLAGS% src\tcp_socket.cpp client_server\server.cpp -o bin\server.exe -lws2_32
if errorlevel 1 exit /b 1

echo [2/2] client.exe ...
"%CXX%" %FLAGS% src\tcp_socket.cpp client_server\client.cpp -o bin\client.exe -lws2_32
if errorlevel 1 exit /b 1

echo.
echo BUILD OK: bin\server.exe  bin\client.exe