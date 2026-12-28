@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
if not exist build mkdir build
windres app/pieces.rc -O coff -o build/pieces.o || exit /b 1
g++ -std=c++23 -O2 -static -mwindows app/main.cpp classes/board.cpp namespaces/eval.cpp namespaces/movegen.cpp namespaces/search.cpp build/pieces.o -o build/StockSadit.exe -lgdiplus -lgdi32 -luser32 -lshlwapi -ladvapi32 -lmfreadwrite -lmfplat -lmfuuid -lxaudio2_8 -lole32 || exit /b 1
echo Built build\StockSadit.exe
