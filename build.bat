@echo off
REM Build with MinGW-w64 (g++ in PATH)
g++ main.cpp -o PLANK-OS.exe -std=c++17 -Os -s -mwindows -municode -static -static-libgcc -static-libstdc++ -Wl,--gc-sections
if errorlevel 1 exit /b 1
echo Build complete: PLANK-OS.exe
for %%I in (PLANK-OS.exe) do echo Size: %%~zI bytes
