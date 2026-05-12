@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Direct test installer for a single UE project folder. No Inno Setup required.
rem Copies this source plugin into <ProjectRoot>\Plugins\PointPlacerControl.

set "SCRIPT_DIR=%~dp0"
set "ROOT_DIR=%SCRIPT_DIR%.."
set "PLUGIN_NAME=PointPlacerControl"

echo ============================================================
echo PointPlacerControl project-level source install test
echo ============================================================
echo.
echo Paste the UE project root folder that directly contains the .uproject file.
echo Example: D:\UEProjects\MyProject
echo.
set /p "PROJECT_ROOT=Project root: "
set "PROJECT_ROOT=%PROJECT_ROOT:"=%"

if not exist "%PROJECT_ROOT%\*.uproject" (
    echo [ERROR] No .uproject file found directly in:
    echo "%PROJECT_ROOT%"
    pause
    exit /b 1
)

set "DEST_ROOT=%PROJECT_ROOT%\Plugins"
set "DEST_PLUGIN=%DEST_ROOT%\%PLUGIN_NAME%"

if not exist "%DEST_ROOT%" mkdir "%DEST_ROOT%"
if exist "%DEST_ROOT%\PointPlacerControl" (
    echo Removing old PointPlacerControl plugin folder:
    echo "%DEST_ROOT%\PointPlacerControl"
    rmdir /s /q "%DEST_ROOT%\PointPlacerControl"
)
if exist "%DEST_PLUGIN%" (
    echo Removing old plugin folder:
    echo "%DEST_PLUGIN%"
    rmdir /s /q "%DEST_PLUGIN%"
)

mkdir "%DEST_PLUGIN%"

xcopy "%ROOT_DIR%\%PLUGIN_NAME%.uplugin" "%DEST_PLUGIN%\" /y >nul
xcopy "%ROOT_DIR%\Source" "%DEST_PLUGIN%\Source\" /e /i /y >nul
if exist "%ROOT_DIR%\Config" xcopy "%ROOT_DIR%\Config" "%DEST_PLUGIN%\Config\" /e /i /y >nul
if exist "%ROOT_DIR%\Resources" xcopy "%ROOT_DIR%\Resources" "%DEST_PLUGIN%\Resources\" /e /i /y >nul
if exist "%ROOT_DIR%\Samples" xcopy "%ROOT_DIR%\Samples" "%DEST_PLUGIN%\Samples\" /e /i /y >nul
if exist "%ROOT_DIR%\README.md" xcopy "%ROOT_DIR%\README.md" "%DEST_PLUGIN%\" /y >nul

if exist "%DEST_PLUGIN%\Binaries" rmdir /s /q "%DEST_PLUGIN%\Binaries"
if exist "%DEST_PLUGIN%\Intermediate" rmdir /s /q "%DEST_PLUGIN%\Intermediate"
if exist "%DEST_PLUGIN%\Saved" rmdir /s /q "%DEST_PLUGIN%\Saved"

echo.
echo [OK] Installed to:
echo "%DEST_PLUGIN%"
echo.
echo Next steps:
echo 1. Right-click the .uproject and choose Generate Visual Studio project files.
echo 2. Build the project Editor target through Visual Studio or VSCode.
echo 3. Open the project and enable Point Placer Control(PPC) if needed.
pause
exit /b 0
