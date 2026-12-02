@echo off
rem Usage: build.bat <target>   e.g. Navi_VST3, Navi_Standalone, or NaviTests
if not exist V:\Navi\CMakeLists.txt subst V: "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
set CM=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake
set PATH=%CM%\CMake\bin;%CM%\Ninja;%PATH%
if not exist V:\Navi\build\tmp mkdir V:\Navi\build\tmp
set TEMP=V:\Navi\build\tmp
set TMP=V:\Navi\build\tmp
cd /d V:\Navi
if not exist build\CMakeCache.txt cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build --target %1 2>&1
