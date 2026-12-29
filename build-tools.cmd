@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
if not exist build mkdir build
if not exist build\tools mkdir build\tools
for %%f in (classes\*.cpp namespaces\*.cpp) do (
  g++ -std=c++23 -O2 -c "%%f" -o "build\tools\%%~nf.o" || exit /b 1
)
for %%f in (uci match) do (
  g++ -std=c++23 -O2 -static tools\%%f.cpp build/tools/*.o -o build\StockSadit-%%f.exe || exit /b 1
)
echo Built UCI and match tools.
