@echo off
REM ------------------------------------------------------------------
REM Build the C++ Hospital Management engine with MinGW (targets C++14).
REM
REM SQLite ships as C, not C++, so we compile it once with gcc into
REM sqlite3.o and then link it with the C++ code built by g++. The .o is
REM cached, so only the first build pays the SQLite cost.
REM
REM Run this from the cpp-backend folder:  build.bat
REM ------------------------------------------------------------------

REM --- step 1: compile SQLite as C (only if not already built) ---
if not exist sqlite3.o (
    echo Compiling bundled SQLite ^(one-time^) ...
    gcc -c -O2 -DSQLITE_THREADSAFE=0 sqlite3.c -o sqlite3.o
    if %ERRORLEVEL% neq 0 (
        echo.
        echo SQLITE BUILD FAILED.
        exit /b %ERRORLEVEL%
    )
)

REM --- step 2: compile our C++ and link against sqlite3.o ---
echo Building hospital.exe ...
g++ -std=c++14 -Wall -O2 hospital.cpp main.cpp sqlite3.o -o hospital.exe

if %ERRORLEVEL% neq 0 (
    echo.
    echo BUILD FAILED.
    exit /b %ERRORLEVEL%
)

echo Build OK.  Run it with:  hospital.exe
