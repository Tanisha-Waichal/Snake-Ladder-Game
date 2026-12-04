
@echo off
title Snakes and Ladders Game
cd /d "%~dp0"

set "PATH=%~dp0;C:\msys64\ucrt64\bin;%PATH%"

echo ==========================================
echo          SNAKES AND LADDERS
echo ==========================================
echo Controls:
echo SPACE / ENTER / R = Roll dice
echo Mouse click       = Roll dice
echo S                 = Save game
echo L                 = Load game
echo N                 = New game
echo ESC               = Exit
echo ==========================================

if not exist "snake_ladder.exe" (
    echo Game executable not found.
    echo Please run compile.bat first.
    pause
    exit /b 1
)

snake_ladder.exe --players 3 --bots 1

pause
