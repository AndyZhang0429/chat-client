@echo off
if not exist .\build\ (mkdir .\build\)
cd build
del *.* > nul /S /Q
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release ..
cmake --build . 