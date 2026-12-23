@echo off
setlocal

REM Generate Unreal project files for LibrarySimulator.
REM Place this BAT file next to LibrarySimulator.uproject.

set "PROJECT_DIR=%~dp0"
set "PROJECT_FILE=%PROJECT_DIR%LibrarySimulator.uproject"
set "ENGINE_ROOT=C:\Users\User\Epic Games\UE_5.9"
set "BUILD_SCRIPT=%ENGINE_ROOT%\Engine\Build\BatchFiles\Build.bat"

echo.
echo ==========================================
echo  LibrarySimulator - Generate Project Files
echo ==========================================
echo.

if not exist "%PROJECT_FILE%" (
    echo ERROR: Cannot find LibrarySimulator.uproject:
    echo "%PROJECT_FILE%"
    echo Place this BAT file next to the .uproject file.
    pause
    exit /b 1
)

if not exist "%BUILD_SCRIPT%" (
    echo ERROR: Cannot find Unreal Build.bat:
    echo "%BUILD_SCRIPT%"
    echo.
    echo Edit ENGINE_ROOT in this BAT file to match your UE installation.
    pause
    exit /b 1
)

echo Project: "%PROJECT_FILE%"
echo Engine:  "%ENGINE_ROOT%"
echo.
echo Generating project files using UnrealBuildTool...
echo.

call "%BUILD_SCRIPT%" -projectfiles -project="%PROJECT_FILE%" -game -engine -progress

if errorlevel 1 (
    echo.
    echo ERROR: UnrealBuildTool failed to generate project files.
    pause
    exit /b 1
)

echo.
echo Project files generated successfully.
echo Reopen LibrarySimulator.uproject in Rider.
echo.
pause
exit /b 0
