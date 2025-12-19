@echo off
set "TOOLS_DIR=%~dp0tools"
set "PATH=%TOOLS_DIR%\cmake\bin;%PATH%"
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if exist "twinx\pc\build" rmdir /s /q "twinx\pc\build"
mkdir "twinx\pc\build"
cd twinx\pc\build
echo Configuring...
cmake -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release .. > build_log.txt 2>&1
if %errorlevel% neq 0 (
    echo Configuration Failed
    exit /b 1
)
echo Building...
cmake --build . --verbose >> build_log.txt 2>&1
