@echo off
echo ========================================
echo Building Twinx Android App (SIMPLIFIED)
echo ========================================

:: Add local tools to PATH
set "TOOLS_DIR=%~dp0tools"
if exist "%TOOLS_DIR%\gradle-8.7\bin" (
    echo Using local Gradle...
    set "PATH=%TOOLS_DIR%\gradle-8.7\bin;%PATH%"
)

echo JAVA_HOME: %JAVA_HOME%
java -version
call gradle -v

cd twinx\android
call gradle assembleDebug
if %errorlevel% neq 0 exit /b 1

echo Build Complete.
