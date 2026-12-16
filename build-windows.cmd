@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "QT_QPA_PLATFORM=offscreen"
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build -j4 || exit /b 1
ctest --test-dir build --output-on-failure || exit /b 1
python portable.py build local-portable || exit /b 1
local-portable\NRT.exe --smoke || exit /b 1
echo Ready: local-portable\NRT.exe
