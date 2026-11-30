@echo off
echo =======================================================
echo Compiling DOTA 2 Courier Web Simulator (C++ Backend)...
echo =======================================================

g++ -std=c++17 -static -static-libgcc -static-libstdc++ src/main.cpp src/Queue.cpp src/Graph.cpp src/DotaEngine.cpp src/Database.cpp src/HttpServer.cpp -o Dota2Courier.exe -lws2_32 -lsqlite3

if %ERRORLEVEL% EQU 0 (
    echo.
    echo [BUILD SUCCESS] Dota2Courier.exe siap dijalankan!
    echo Jalankan Web Server:   .\Dota2Courier.exe
    echo Jalankan Console CLI:  .\Dota2Courier.exe -c
    echo.
) else (
    echo.
    echo [BUILD ERROR] Kompilasi gagal.
)
