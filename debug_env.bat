@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
echo ========================================
echo Checking Environment
echo ========================================
where cl
cl
echo ========================================
echo Checking CMake
echo ========================================
set "TOOLS_DIR=%~dp0tools"
set "PATH=%TOOLS_DIR%\cmake\bin;%PATH%"
cmake --version
cmake --help
