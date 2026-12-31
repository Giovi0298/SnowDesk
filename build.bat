@echo off
rem Compila SnowDesk.exe da Windows / Builds SnowDesk.exe on Windows.
rem Serve Zig / needs Zig:  pip install ziglang==0.17.1
cd /d "%~dp0src"
if not exist ..\dist mkdir ..\dist
python -m ziglang c++ -target x86_64-windows-gnu -s -O2 -std=c++17 -municode -mwindows main.cpp app.rc -o ..\dist\SnowDesk.exe -lgdi32 -lgdiplus -lole32 -loleaut32 -lshell32 -luuid -lwinmm -ladvapi32 -luser32
