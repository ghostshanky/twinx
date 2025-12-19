@echo off
echo ========================================
echo Building Twinx Windows Service (SIMPLIFIED)
echo ========================================

:: Add local tools to PATH
set "TOOLS_DIR=%~dp0tools"
if exist "%TOOLS_DIR%\cmake\bin" (
    echo Using local CMake...
    set "PATH=%TOOLS_DIR%\cmake\bin;%PATH%"
)

:: Setup MSVC
set "VS_PATH=C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools"
if exist "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" (
    call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat"
) else (
    echo Warning: vcvars64.bat not found at known location.
)

:: Build
if exist "twinx\pc\build" rmdir /s /q "twinx\pc\build"
mkdir "twinx\pc\build"
cd "twinx\pc\build"

echo Configuring...
cmake -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release ..
if %errorlevel% neq 0 exit /b 1

echo Building...
cmake --build . --verbose
if %errorlevel% neq 0 exit /b 1

echo Build Complete.
