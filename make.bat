@echo off
setlocal enabledelayedexpansion
REM Auto-Guard Firmware Master Control Script
REM This script provides easy commands for all firmware operations

REM Default values
set "BOARD=nrf52dk/nrf52832"
set "BUILD_TYPE=debug"
REM Set default NCS version only if not already set
if not defined NCS_VERSION set "NCS_VERSION=v2.9.2"

REM Parse command
set "COMMAND=%~1"
if "%COMMAND%"=="" goto :show_help

REM Parse additional parameters for all commands that support them
if "%COMMAND%"=="build" goto :parse_args
if "%COMMAND%"=="flash" goto :parse_args
if "%COMMAND%"=="flashonly" goto :parse_args
if "%COMMAND%"=="erase" goto :parse_args
if "%COMMAND%"=="launch" goto :parse_args
if "%COMMAND%"=="install" goto :parse_args

REM Handle different commands
if "%COMMAND%"=="install" goto :install
if "%COMMAND%"=="build" goto :build
if "%COMMAND%"=="flash" goto :flash
if "%COMMAND%"=="flashonly" goto :flashonly
if "%COMMAND%"=="erase" goto :erase
if "%COMMAND%"=="clean" goto :clean
if "%COMMAND%"=="list" goto :list
if "%COMMAND%"=="launch" goto :launch
if "%COMMAND%"=="help" goto :show_help
if "%COMMAND%"=="-h" goto :show_help
if "%COMMAND%"=="--help" goto :show_help

echo Error: Unknown command '%COMMAND%'
echo Use 'make help' to see available commands
exit /b 1

:parse_args
REM Parse additional parameters
if "%~2"=="" goto :execute_command
if "%~2"=="-b" (
    set "BOARD=%~3"
    shift
    shift
    shift
    goto :parse_args
)
if "%~2"=="-t" (
    set "BUILD_TYPE=%~3"
    shift
    shift
    shift
    goto :parse_args
)
if "%~2"=="-n" (
    set "NCS_VERSION=%~3"
    shift
    shift
    shift
    goto :parse_args
)
if "%~2"=="-u" (
    set "UPDATE_WEST=1"
    shift
    shift
    goto :parse_args
)
if "%~2"=="-c" (
    set "FORCE_CLEAN=1"
    shift
    shift
    goto :parse_args
)
if "%~2"=="--clean" (
    set "FORCE_CLEAN=1"
    shift
    shift
    goto :parse_args
)
if "%~2"=="-p" (
    set "PRISTINE_BUILD=1"
    shift
    shift
    goto :parse_args
)
if "%~2"=="--pristine" (
    set "PRISTINE_BUILD=1"
    shift
    shift
    goto :parse_args
)
if "%~2"=="-f" (
    set "FORCE_INSTALL=1"
    shift
    shift
    goto :parse_args
)
if "%~2"=="--force" (
    set "FORCE_INSTALL=1"
    shift
    shift
    goto :parse_args
)
shift
goto :parse_args

:execute_command
REM For build commands, check if NCS_VERSION environment variable is set
REM (This will override the default or -n parameter)
if "%COMMAND%"=="build" goto :check_env_and_build
if "%COMMAND%"=="flash" goto :check_env_and_flash
if "%COMMAND%"=="flashonly" goto :check_env_and_flashonly
if "%COMMAND%"=="erase" goto :check_env_and_erase
if "%COMMAND%"=="launch" goto :launch
if "%COMMAND%"=="install" goto :install

:check_env_and_build
REM Check if NCS_VERSION environment variable is set for build commands
where west >nul 2>&1
if %errorLevel% equ 0 (
    REM We're in a nrfutil terminal, check if NCS_VERSION is different from default
    if not "%NCS_VERSION%"=="v2.9.2" (
        echo Detected NCS Version from environment: %NCS_VERSION%
        REM NCS_VERSION is already set from environment, use it
    ) else (
        echo Using NCS Version: %NCS_VERSION%
    )
) else (
    echo Using NCS Version: %NCS_VERSION%
)
goto :build

:check_env_and_flash
REM Check if NCS_VERSION environment variable is set for flash commands
where west >nul 2>&1
if %errorLevel% equ 0 (
    REM We're in a nrfutil terminal, check if NCS_VERSION is different from default
    if not "%NCS_VERSION%"=="v2.9.2" (
        echo Detected NCS Version from environment: %NCS_VERSION%
        REM NCS_VERSION is already set from environment, use it
    ) else (
        echo Using NCS Version: %NCS_VERSION%
    )
) else (
    echo Using NCS Version: %NCS_VERSION%
)
goto :flash

:check_env_and_flashonly
REM Check if NCS_VERSION environment variable is set for flashonly commands
where west >nul 2>&1
if %errorLevel% equ 0 (
    REM We're in a nrfutil terminal, check if NCS_VERSION is different from default
    if not "%NCS_VERSION%"=="v2.9.2" (
        echo Detected NCS Version from environment: %NCS_VERSION%
        REM NCS_VERSION is already set from environment, use it
    ) else (
        echo Using NCS Version: %NCS_VERSION%
    )
) else (
    echo Using NCS Version: %NCS_VERSION%
)
goto :flashonly

:check_env_and_erase
REM Check if NCS_VERSION environment variable is set for erase commands
where west >nul 2>&1
if %errorLevel% equ 0 (
    REM We're in a nrfutil terminal, check if NCS_VERSION is different from default
    if not "%NCS_VERSION%"=="v2.9.2" (
        echo Detected NCS Version from environment: %NCS_VERSION%
        REM NCS_VERSION is already set from environment, use it
    ) else (
        echo Using NCS Version: %NCS_VERSION%
    )
) else (
    echo Using NCS Version: %NCS_VERSION%
)
goto :erase

:install
echo ==========================================
echo Installing Nordic Connect SDK...
echo ==========================================
echo Installing NCS Version: %NCS_VERSION%
if defined FORCE_INSTALL (
    echo Force reinstall enabled
    call "%~dp0scripts\script_win\install_ncs_windows.bat" --force %NCS_VERSION%
) else (
    call "%~dp0scripts\script_win\install_ncs_windows.bat" %NCS_VERSION%
)
if errorlevel 1 (
    echo Error: Installation failed
    exit /b 1
)
echo.
echo Installation completed successfully!
echo Next steps:
echo 1. Launch terminal: .\make.bat launch
echo 2. Build firmware: .\make.bat build
goto :end

:build
echo ==========================================
echo Building Auto-Guard Firmware...
echo ==========================================

REM NCS version detection is handled at the command level

echo Board: %BOARD%
echo Build Type: %BUILD_TYPE%
echo NCS Version: %NCS_VERSION%
echo ==========================================
if defined UPDATE_WEST (
    if defined FORCE_CLEAN (
        if defined PRISTINE_BUILD (
            echo Calling build script with -u -c -p flags...
            call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a build -n %NCS_VERSION% -u -c -p
        ) else (
            echo Calling build script with -u -c flags...
            call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a build -n %NCS_VERSION% -u -c
        )
    ) else (
        if defined PRISTINE_BUILD (
            echo Calling build script with -u -p flags...
            call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a build -n %NCS_VERSION% -u -p
        ) else (
            echo Calling build script with -u flag...
            call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a build -n %NCS_VERSION% -u
        )
    )
) else if defined FORCE_CLEAN (
    if defined PRISTINE_BUILD (
        echo Calling build script with -c -p flags...
        call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a build -n %NCS_VERSION% -c -p
    ) else (
        echo Calling build script with -c flag...
        call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a build -n %NCS_VERSION% -c
    )
) else (
    if defined PRISTINE_BUILD (
        echo Calling build script with -p flag...
        call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a build -n %NCS_VERSION% -p
    ) else (
        echo Calling build script with no flags...
        call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a build -n %NCS_VERSION%
    )
)
echo Build script completed with exit code: %errorLevel%
if errorlevel 1 (
    echo Error: Build failed
    exit /b 1
)
echo.
echo Build completed successfully!
echo Binary location: build\zephyr\zephyr.hex
goto :end

:flash
echo ==========================================
echo Flashing Auto-Guard Firmware...
echo ==========================================

echo Board: %BOARD%
echo Build Type: %BUILD_TYPE%
echo NCS Version: %NCS_VERSION%
echo ==========================================
if defined UPDATE_WEST (
    call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a flash -n %NCS_VERSION% -u
) else (
    call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a flash -n %NCS_VERSION%
)
if errorlevel 1 (
    echo Error: Flash failed
    exit /b 1
)
echo.
echo Flash completed successfully!
goto :end

:flashonly
echo ==========================================
echo Flashing Auto-Guard Firmware (No Rebuild)...
echo ==========================================

echo Board: %BOARD%
echo Build Type: %BUILD_TYPE%
echo NCS Version: %NCS_VERSION%
echo ==========================================

REM Check if build exists
if not exist "build\merged.hex" (
    echo Error: No build found! Please run 'make build' first.
    echo Or use 'make flash' to build and flash in one step.
    exit /b 1
)

echo Build found, proceeding to flash...
if defined UPDATE_WEST (
    call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a flash -n %NCS_VERSION% -u
) else (
    call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a flash -n %NCS_VERSION%
)
if errorlevel 1 (
    echo Error: Flash failed
    exit /b 1
)
echo.
echo Flash completed successfully!
goto :end

:erase
echo ==========================================
echo Erasing Auto-Guard Firmware...
echo ==========================================

echo Board: %BOARD%
echo NCS Version: %NCS_VERSION%
echo ==========================================
call "%~dp0scripts\script_win\build_final.bat" -b %BOARD% -t %BUILD_TYPE% -a erase -n %NCS_VERSION%
if errorlevel 1 (
    echo Error: Erase failed
    exit /b 1
)
echo.
echo Erase completed successfully!
goto :end

:launch
echo ==========================================
echo Launching Terminal with NCS Environment...
echo ==========================================
echo NCS Version: %NCS_VERSION%
echo ==========================================
echo.
echo Launching terminal with: nrfutil sdk-manager toolchain launch --ncs-version %NCS_VERSION% --terminal
echo.
echo After the terminal opens, you can use:
echo   .\make.bat build
echo   .\make.bat flash
echo   .\make.bat erase
echo.
nrfutil sdk-manager toolchain launch --ncs-version %NCS_VERSION% --terminal
goto :end

:clean
echo ==========================================
echo Cleaning Auto-Guard Firmware...
echo ==========================================
call "%~dp0scripts\script_win\cleanup.bat"
if errorlevel 1 (
    echo Error: Cleanup failed
    exit /b 1
)
echo.
echo Cleanup completed successfully!
goto :end

:list
echo ==========================================
echo Listing Available Toolchains...
echo ==========================================
powershell -ExecutionPolicy Bypass -File "%~dp0scripts\script_win\list_toolchains.ps1"
goto :end

REM Prevent fall-through to help section
exit /b 0

:show_help
echo.
echo ==========================================
echo Auto-Guard Firmware Master Control Script
echo ==========================================
echo.
echo Usage: .\make.bat [COMMAND] [OPTIONS]
echo.
echo Commands:
echo   install [OPTIONS]     Install Nordic Connect SDK and toolchains
echo   launch [OPTIONS]     Launch terminal with NCS environment
echo   build [OPTIONS]      Build the firmware
echo   flash [OPTIONS]      Build and flash the firmware to device
echo   flashonly [OPTIONS]  Flash existing build (no rebuild)
echo   erase [OPTIONS]      Erase the device
echo   clean                Clean build artifacts and temporary files
echo   list                 List available NCS versions and toolchains
echo   help                 Show this help message
echo.
echo Install Options:
echo   -n VERSION           NCS version to install (default: v2.9.2)
echo   -f, --force          Force reinstall even if version already installed
echo.
echo Build Options:
echo   -b BOARD             Target board (default: nrf52dk/nrf52832)
echo   -t TYPE              Build type: debug, release (default: debug)
echo   -n VERSION           NCS version (auto-detected from environment, or default: v2.9.2)
echo   -u                   Force west workspace update (default: skip)
echo   -c, --clean          Force clean build (default: skip if build exists)
echo   -p, --pristine       Force pristine build (clean and rebuild everything)
echo.
echo Examples:
echo   Install Commands:
echo     .\make.bat install
echo     .\make.bat install -n v2.9.2
echo     .\make.bat install -n v3.1.0
echo     .\make.bat install -f              # Force reinstall default version
echo     .\make.bat install -n v3.1.0 -f   # Force reinstall specific version
echo.
echo   Development Commands:
echo     .\make.bat launch
echo     .\make.bat launch -n v2.9.2
echo     .\make.bat build                    # Auto-detects NCS version from environment
echo     .\make.bat build -b nrf52dk/nrf52832 -t debug
echo     .\make.bat build -n v2.9.2         # Override auto-detection
echo     .\make.bat build -u                 # Build with west workspace update
echo     .\make.bat build -c                 # Force clean build
echo     .\make.bat build -p                 # Force pristine build
echo     .\make.bat flash                    # Build and flash (auto-detects NCS version)
echo     .\make.bat flashonly                # Flash existing build (no rebuild)     
echo     .\make.bat flash -b nrf52dk/nrf52832
echo     .\make.bat erase                    # Auto-detects NCS version from environment
echo     .\make.bat clean
echo     .\make.bat list
echo.
echo Prerequisites for build/flash/erase:
echo   Terminal launched with: nrfutil sdk-manager toolchain launch --ncs-version VERSION --terminal
echo.
echo Quick Start:
echo   1. .\make.bat install
echo   2. .\make.bat launch -n v2.9.2    # This opens a new terminal with NCS environment
echo   3. In the opened terminal: .\make.bat build
echo   4. In the opened terminal: .\make.bat flash
echo.
echo IMPORTANT: Build/flash/erase commands must be run from within a launched NCS terminal!
echo.
goto :end

:end
echo.
