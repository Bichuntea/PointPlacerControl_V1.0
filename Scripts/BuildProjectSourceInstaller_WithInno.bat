@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Build a project-level source-code EXE installer for Point Placer Control(PPC).
rem This script does NOT call Unreal RunUAT.
rem It embeds the plugin source files and installs them into selected UE project folders:
rem <ProjectRoot>\Plugins\PointPlacerControl
rem Prerequisite: Inno Setup 6.

set "SCRIPT_DIR=%~dp0"
set "ROOT_DIR=%SCRIPT_DIR%.."
set "PLUGIN_NAME=PointPlacerControl"
set "ISS_FILE=%ROOT_DIR%\Installer\PointPlacerControlInstaller_ProjectLevel.iss"
set "DIST_ROOT=%ROOT_DIR%\Dist\ProjectSource"
set "OUT_BASE=PointPlacerControl_PPC_1.0_ProjectSource_UE5_Setup"

if not exist "%ISS_FILE%" (
    echo [ERROR] Inno Setup script not found:
    echo "%ISS_FILE%"
    pause
    exit /b 1
)

if not exist "%ROOT_DIR%\%PLUGIN_NAME%.uplugin" (
    echo [ERROR] Plugin descriptor not found:
    echo "%ROOT_DIR%\%PLUGIN_NAME%.uplugin"
    pause
    exit /b 1
)

if not exist "%ROOT_DIR%\Source" (
    echo [ERROR] Source folder not found:
    echo "%ROOT_DIR%\Source"
    pause
    exit /b 1
)

set "ISCC="
if exist "%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not defined ISCC if exist "%ProgramFiles%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup 6\ISCC.exe"

if not defined ISCC (
    echo [WARN] ISCC.exe was not found in the default Inno Setup 6 locations.
    echo Example: C:\Program Files ^(x86^)\Inno Setup 6\ISCC.exe
    set /p "ISCC=Paste full path to ISCC.exe: "
    set "ISCC=!ISCC:"=!"
)

if not exist "%ISCC%" (
    echo [ERROR] ISCC.exe not found:
    echo "%ISCC%"
    echo Install Inno Setup 6 or enter the correct ISCC.exe path.
    pause
    exit /b 1
)

if not exist "%DIST_ROOT%" mkdir "%DIST_ROOT%"

echo ============================================================
echo Building PointPlacerControl PPC 1.0 Project-Level Source EXE installer
echo ISCC:   "%ISCC%"
echo Source: "%ROOT_DIR%"
echo Output: "%DIST_ROOT%\%OUT_BASE%.exe"
echo ============================================================
echo.

"%ISCC%" "/DSourcePluginRoot=%ROOT_DIR%" "/DOutputDir=%DIST_ROOT%" "/DOutputBaseFilename=%OUT_BASE%" "%ISS_FILE%"

if errorlevel 1 (
    echo.
    echo [ERROR] Inno Setup failed to build the project-level source installer.
    pause
    exit /b 1
)

echo.
echo [OK] Project-level source installer created:
echo "%DIST_ROOT%\%OUT_BASE%.exe"
echo.
echo This installer installs the source plugin into selected UE projects under:
echo ^<ProjectRoot^>\Plugins\PointPlacerControl
echo.
echo Users must regenerate project files and build the project Editor target after installation.
pause
exit /b 0
