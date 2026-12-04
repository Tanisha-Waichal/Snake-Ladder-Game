
@echo off
title Compile Snakes and Ladders
cd /d "%~dp0"

echo ==========================================
echo       COMPILING SNAKES AND LADDERS
echo ==========================================

set "PATH=C:\msys64\ucrt64\bin;%PATH%"

if not exist "Snake & Ladder.cpp" (
    echo ERROR: C++ source file not found.
    pause
    exit /b 1
)

g++ -std=c++11 "Snake & Ladder.cpp" -o snake_ladder.exe -lfreeglut -lopengl32 -lglu32

if errorlevel 1 (
    echo.
    echo COMPILATION FAILED.
    pause
    exit /b 1
)

echo.
echo COMPILATION SUCCESSFUL!
echo Created snake_ladder.exe
pause
