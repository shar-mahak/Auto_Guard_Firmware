@echo off
REM Auto-Guard Firmware Build Script - Final Version
REM This script should be run from a terminal launched with nrfutil

setlocal

REM Default values
set "BOARD=nrf52dk/nrf52832"
set "BUILD_TYPE=debug"
set "ACTION=build"
set "NCS_VERSION=v2.9.2"
set "UPDATE_WEST=0"

REM Parse command line arguments
:parse_args
if "%~1"=="" goto :args_done
if "%~1"=="-b" (
    set "BOARD=%~2"
    shift
    shift
    goto :parse_args
)
if "%~1"=="-t" (
    set "BUILD_TYPE=%~2"
    shift
    shift
    goto :parse_args
)
if "%~1"=="-a" (
    set "ACTION=%~2"
    shift
    shift
    goto :parse_args
)
if "%~1"=="-n" (
    set "NCS_VERSION=%~2"
    shift
    shift
    goto :parse_args
)
if "%~1"=="-u" (
    set "UPDATE_WEST=1"
    shift
    goto :parse_args
)
if "%~1"=="-c" (
    set "FORCE_CLEAN=1"
    shift
    goto :parse_args
)
if "%~1"=="--clean" (
    set "FORCE_CLEAN=1"
    shift
    goto :parse_args
)
if "%~1"=="-p" (
    set "PRISTINE_BUILD=1"
    shift
    goto :parse_args
)
if "%~1"=="--pristine" (
    set "PRISTINE_BUILD=1"
    shift
    goto :parse_args
)
if "%~1"=="-h" goto :show_help
shift
goto :parse_args

:args_done

echo ==========================================
echo Auto-Guard Firmware Build System
echo ==========================================
echo Board: %BOARD%
echo Build Type: %BUILD_TYPE%
echo Action: %ACTION%
echo NCS Version: %NCS_VERSION%
echo Toolchain: Auto-detected from toolchains.json
echo ==========================================

REM Check if NCS version exists
set "NCS_ROOT=C:\ncs\%NCS_VERSION%"
if not exist "%NCS_ROOT%" (
    echo Error: NCS version %NCS_VERSION% not found at %NCS_ROOT%
    echo Available versions:
    dir C:\ncs\v* /b 2>nul
    exit /b 1
)

echo Setting up environment for NCS %NCS_VERSION% (toolchain auto-detected)...

REM Get toolchain information using PowerShell script
echo Getting toolchain information for NCS %NCS_VERSION%...
REM Get the project root directory (where make.bat is located)
REM Since this script is called from the project root, we can use the current directory
set "PROJECT_ROOT=%CD%"
REM Get the PowerShell script path
set "POWERSHELL_SCRIPT=%PROJECT_ROOT%\scripts\script_win\get_toolchain_info.ps1"

for /f "usebackq delims=" %%i in (`powershell -ExecutionPolicy Bypass -File "%POWERSHELL_SCRIPT%" -NcsVersion "%NCS_VERSION%" -NcsRoot "C:\ncs" 2^>nul`) do (
    for /f "tokens=1* delims==" %%a in ("%%i") do (
        set "%%a=%%b"
    )
)

REM Verify toolchain information was retrieved
if not defined TOOLCHAIN_DIR (
    echo Error: Failed to determine toolchain directory
    exit /b 1
)

echo Toolchain bundle found: %TOOLCHAIN_BUNDLE_ID%
echo Toolchain directory: %TOOLCHAIN_DIR%
echo ARM toolchain path: %ARM_TOOLCHAIN_PATH%
echo Toolchain variant: %TOOLCHAIN_VARIANT%


REM Set environment variables
set "NCS_ROOT=%NCS_ROOT%"
set "ZEPHYR_TOOLCHAIN_VARIANT=%TOOLCHAIN_VARIANT%"

REM Set ZEPHYR_BASE to point to NCS zephyr directory
set "ZEPHYR_BASE=%NCS_ROOT%\zephyr"
echo Set ZEPHYR_BASE to: %ZEPHYR_BASE%

REM Add toolchain to PATH
set "PATH=%TOOLCHAIN_DIR%\bin;%PATH%"
echo Added toolchain to PATH: %TOOLCHAIN_DIR%\bin

REM Add Zephyr scripts to PATH
set "ZEPHYR_SCRIPTS_PATH=%NCS_ROOT%\zephyr\scripts"
set "PATH=%ZEPHYR_SCRIPTS_PATH%;%PATH%"
echo Added Zephyr scripts to PATH: %ZEPHYR_SCRIPTS_PATH%

REM Set toolchain-specific environment variables
if "%TOOLCHAIN_VARIANT%"=="zephyr" (
    set "ZEPHYR_SDK_INSTALL_DIR=%ARM_TOOLCHAIN_PATH%"
    echo Using Zephyr SDK toolchain
    echo   ZEPHYR_SDK_INSTALL_DIR: %ARM_TOOLCHAIN_PATH%
) else (
    set "GNUARMEMB_TOOLCHAIN_PATH=%ARM_TOOLCHAIN_PATH%"
    echo Using GNU ARM Embedded toolchain
    echo   GNUARMEMB_TOOLCHAIN_PATH: %ARM_TOOLCHAIN_PATH%
)

REM Set CMake variables as environment variables
set "CMAKE_BUILD_TYPE=%BUILD_TYPE%"
if "%BUILD_TYPE%"=="debug" (
    set "CONFIG_DEBUG=y"
    set "CONFIG_LOG_DEFAULT_LEVEL=4"
)

echo.
echo Environment variables set:
echo   NCS_ROOT: %NCS_ROOT%
echo   ZEPHYR_BASE: %ZEPHYR_BASE%
echo   ZEPHYR_TOOLCHAIN_VARIANT: %ZEPHYR_TOOLCHAIN_VARIANT%

REM Check if west is available
where west >nul 2>&1
if errorlevel 1 (
    echo Error: west command not found!
    echo Please ensure the environment is set up correctly
    echo You may need to run: nrfutil sdk-manager toolchain launch --ncs-version %NCS_VERSION% --terminal
    exit /b 1
)

echo.
echo west command found, proceeding with build...

REM Update west workspace only if requested
if "%UPDATE_WEST%"=="1" (
    echo Updating west workspace...
    west update
    if errorlevel 1 (
        echo Error: Failed to update west workspace
        exit /b 1
    )
) else (
    echo Skipping west workspace update (use -u flag to force update)
)

REM Copy the key file to the expected location for sysbuild
echo Copying MCUboot key file to expected location...
if exist "%PROJECT_ROOT%\firmware\weware_ag3.0_private_key.pem" (
    copy "%PROJECT_ROOT%\firmware\weware_ag3.0_private_key.pem" "%ZEPHYR_BASE%\share\sysbuild\template\weware_ag3.0_private_key.pem" >nul 2>&1
    if errorlevel 1 (
        echo Warning: Could not copy key file to sysbuild template directory
    ) else (
        echo Key file copied successfully
    )
) else (
    echo Warning: Key file not found in firmware directory
)

REM Handle build vs flash-only actions
if "%ACTION%"=="flash" (
    REM For flash action, check if build exists and is valid
    if exist "build\merged.hex" (
        echo Build already exists, skipping build step...
        echo Proceeding directly to flash...
    ) else (
        echo No existing build found, building first...
        echo Cleaning previous build...
        if exist "build" (
            rmdir /s /q "build" >nul 2>&1
        )
        echo Building project...
        echo Command: west build -p auto -b %BOARD% firmware
        west build -p auto -b %BOARD% firmware
        if errorlevel 1 (
            echo Error: Build failed
            REM Clean up the copied key file
            if exist "%ZEPHYR_BASE%\share\sysbuild\template\weware_ag3.0_private_key.pem" (
                del "%ZEPHYR_BASE%\share\sysbuild\template\weware_ag3.0_private_key.pem" >nul 2>&1
            )
            exit /b 1
        )
    )
) else (
    REM For build action, always build but only clean if forced
    if defined FORCE_CLEAN (
        echo Force clean build requested...
        echo Cleaning previous build...
        if exist "build" (
            rmdir /s /q "build" >nul 2>&1
        )
    )
    echo Building project...
    if defined PRISTINE_BUILD (
        echo Command: west build -p auto -b %BOARD% firmware --pristine
        west build -p auto -b %BOARD% firmware --pristine
    ) else (
        echo Command: west build -p auto -b %BOARD% firmware
        west build -p auto -b %BOARD% firmware
    )
    if errorlevel 1 (
        echo Error: Build failed
        REM Clean up the copied key file
        if exist "%ZEPHYR_BASE%\share\sysbuild\template\weware_ag3.0_private_key.pem" (
            del "%ZEPHYR_BASE%\share\sysbuild\template\weware_ag3.0_private_key.pem" >nul 2>&1
        )
        exit /b 1
    )
)

REM Clean up the copied key file after successful build
if exist "%ZEPHYR_BASE%\share\sysbuild\template\weware_ag3.0_private_key.pem" (
    del "%ZEPHYR_BASE%\share\sysbuild\template\weware_ag3.0_private_key.pem" >nul 2>&1
    echo Key file cleaned up
)

echo.
echo Build process completed successfully!

REM Handle different actions
if "%ACTION%"=="flash" (
    echo Flashing device...
    west flash
    if errorlevel 1 (
        echo Error: Flash failed
        exit /b 1
    )
    echo Flash completed successfully!
) else if "%ACTION%"=="erase" (
    echo Erasing device...
    west flash --erase
    if errorlevel 1 (
        echo Error: Erase failed
        exit /b 1
    )
    echo Erase completed successfully!
)

echo.
echo ==========================================
echo Build process completed successfully!
echo ==========================================

exit /b 0

:show_help
echo.
echo Auto-Guard Firmware Build Script
echo.
echo Usage: %~nx0 [options]
echo.
echo Options:
echo   -b BOARD        Target board (default: nrf52dk/nrf52832)
echo   -t TYPE         Build type: debug, release (default: debug)
echo   -a ACTION       Action: build, flash, erase (default: build)
echo   -n VERSION      NCS version (default: v2.9.2)
echo   -u              Force west workspace update (default: skip)
echo   -c, --clean     Force clean build (default: skip if build exists)
echo   -p, --pristine  Force pristine build (clean and rebuild everything)
echo   -h              Show this help
echo.
echo Examples:
echo   %~nx0
echo   %~nx0 -b nrf52dk/nrf52832 -t debug -a build -n v2.9.2
echo   %~nx0 -a flash
echo.
echo Note: This script must be run from a terminal launched with:
echo   nrfutil sdk-manager toolchain launch --ncs-version VERSION --terminal
echo.
exit /b 0
