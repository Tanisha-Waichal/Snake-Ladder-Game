
@echo off
title Snakes and Ladders - History Analyzer
cd /d "%~dp0"

echo ==========================================
echo          GAME HISTORY ANALYZER
echo ==========================================

if not exist "HistoryAnalyzer.java" (
    echo ERROR: HistoryAnalyzer.java not found.
    pause
    exit /b 1
)

javac HistoryAnalyzer.java

if errorlevel 1 (
    echo Java compilation failed.
    pause
    exit /b 1
)

if not exist "history.log" (
    echo No history found.
    echo Play and finish a game first.
    pause
    exit /b 0
)

java HistoryAnalyzer "%~dp0history.log"
pause
