@echo off
REM Auto-Guard Firmware - Nordic Connect SDK Installation Script for Windows
REM Based on official Nordic Semiconductor documentation using nrfutil sdk-manager
REM https://docs.nordicsemi.com/bundle/ncs-latest/page/nrf/installation/install_ncs.html

REM ==========================================
REM VERSION CONFIGURATION
REM ==========================================
REM Accept version parameter or use default

REM Parse command line arguments
set "NCS_VERSION=v2.9.2"
set "FORCE_REINSTALL=0"
if not "%~1"=="" (
    if "%~1"=="--force" (
        set "FORCE_REINSTALL=1"
        if not "%~2"=="" set "NCS_VERSION=%~2"
    ) else if "%~1"=="-f" (
        set "FORCE_REINSTALL=1"
        if not "%~2"=="" set "NCS_VERSION=%~2"
    ) else (
        set "NCS_VERSION=%~1"
    )
)

REM SEGGER J-Link Software Version
set JLINK_VERSION=V788c

REM nRF Command Line Tools Version
set NRF_TOOLS_VERSION=10-21-0

REM Installation Paths
set NCS_ROOT=C:\ncs
set WORKSPACE_DIR=%NCS_ROOT%

REM ==========================================
REM SCRIPT START
REM ==========================================

echo ==========================================
echo Auto-Guard Firmware - NCS Installation
echo ==========================================
echo Installing NCS Version: %NCS_VERSION%
echo.

REM ==========================================
REM INSTALL NINJA BUILD SYSTEM (PREREQUISITE)
REM ==========================================

echo Installing Ninja Build System...
where ninja >nul 2>&1
if %errorLevel% equ 0 (
    echo ✓ Ninja already installed
) else (
    echo Downloading Ninja v1.11.1...
    powershell -Command "& {[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; Invoke-WebRequest -Uri 'https://github.com/ninja-build/ninja/releases/download/v1.11.1/ninja-win.zip' -OutFile 'ninja.zip'}"
    
    if exist ninja.zip (
        powershell -Command "Expand-Archive -Path 'ninja.zip' -DestinationPath 'ninja_temp' -Force"
        if exist ninja_temp\ninja.exe (
            copy ninja_temp\ninja.exe C:\Windows\System32\ninja.exe >nul 2>&1
            if %errorLevel% equ 0 (
                echo ✓ Ninja installed
            ) else (
                if not exist "C:\ninja" mkdir "C:\ninja"
                copy ninja_temp\ninja.exe C:\ninja\ninja.exe >nul 2>&1
                if %errorLevel% equ 0 (
                    echo ✓ Ninja installed to C:\ninja
                    setx PATH "%PATH%;C:\ninja" >nul 2>&1
                ) else (
                    echo Error: Could not install Ninja
                    pause
                    exit /b 1
                )
            )
            rmdir /s /q ninja_temp >nul 2>&1
            del ninja.zip >nul 2>&1
        ) else (
            echo Error: Failed to extract Ninja
            pause
            exit /b 1
        )
    ) else (
        echo Error: Failed to download Ninja
        pause
        exit /b 1
    )
)

echo.

net session >nul 2>&1
if %errorLevel% neq 0 (
    echo WARNING: Not running as administrator
    echo Some installations may fail
    pause
)

echo This script will install:
echo - SEGGER J-Link Software %JLINK_VERSION%
echo - nRF Command Line Tools %NRF_TOOLS_VERSION%
echo - Nordic Connect SDK %NCS_VERSION%
echo - Complete toolchain via sdk-manager
echo.
set /p confirm="Do you want to proceed? (y/N): "
if /i not "%confirm%"=="y" (
    echo Installation cancelled
    pause
    exit /b 0
)

echo Starting installation...

REM ==========================================
REM Install Prerequisites
REM ==========================================

echo Installing Prerequisites...
set CHOCO_PATH=%ALLUSERSPROFILE%\chocolatey\bin\choco.exe
if not exist "%CHOCO_PATH%" (
    echo Installing Chocolatey...
    powershell -Command "Set-ExecutionPolicy Bypass -Scope Process -Force; [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))" 2>nul
    timeout /t 3 /nobreak >nul
)

echo Downloading SEGGER J-Link Software %JLINK_VERSION%...
set JLINK_URL=https://www.segger.com/downloads/jlink/JLink_Windows_%JLINK_VERSION%_x86_64.exe
set JLINK_INSTALLER="%USERPROFILE%\JLink_Windows_%JLINK_VERSION%_x86_64.exe"

powershell -Command "Invoke-WebRequest -Uri '%JLINK_URL%' -OutFile '%JLINK_INSTALLER%'"
if %errorLevel% neq 0 (
    echo Warning: Failed to download J-Link installer
    echo Please download manually from https://www.segger.com/downloads/jlink/
) else (
    echo ✓ J-Link installer downloaded
    echo Please run %JLINK_INSTALLER% manually to install J-Link Software
    start %JLINK_INSTALLER%
)

echo Installing nRF Command Line Tools...
where nrfutil >nul 2>&1
if %errorLevel% == 0 (
    echo ✓ nRF Command Line Tools already available
    goto :nrfutil_found
)

echo Attempting installation via Chocolatey...
"%CHOCO_PATH%" install -y nrfjprog 2>nul
if %errorLevel% == 0 (
    echo ✓ nRF Command Line Tools installed via Chocolatey
    goto :nrfutil_found
)

echo Manual download required...
set "NRF_TOOLS_URL=https://nsscprodmedia.blob.core.windows.net/prod/software-and-other-downloads/desktop-software/nrf-command-line-tools/sw/versions-%NRF_TOOLS_VERSION%/nrf-command-line-tools-%NRF_TOOLS_VERSION%-win64.zip"
set "NRF_TOOLS_ZIP=%USERPROFILE%\nrf-command-line-tools.zip"

powershell -Command "Invoke-WebRequest -Uri '%NRF_TOOLS_URL%' -OutFile '%NRF_TOOLS_ZIP%'"
if %errorLevel% neq 0 (
    echo Error: Failed to download nRF Command Line Tools
    pause
    exit /b 1
)
echo ✓ Downloaded nRF Command Line Tools

:extract_tools
powershell -Command "Expand-Archive -Path '%NRF_TOOLS_ZIP%' -DestinationPath '%USERPROFILE%\nrf-command-line-tools' -Force"
if %errorLevel% neq 0 (
    echo Warning: Failed to extract nRF Command Line Tools
) else (
    echo ✓ nRF Command Line Tools extracted
    setx PATH "%PATH%;%USERPROFILE%\nrf-command-line-tools\bin" /M
)

:nrfutil_found

set NRFUTIL_PATH=nrfutil
where nrfutil >nul 2>&1
if %errorLevel% neq 0 (
    if exist "%ProgramFiles%\Nordic Semiconductor\nrf-command-line-tools\bin\nrfutil.exe" (
        set NRFUTIL_PATH="%ProgramFiles%\Nordic Semiconductor\nrf-command-line-tools\bin\nrfutil.exe"
    ) else if exist "%USERPROFILE%\nrf-command-line-tools\bin\nrfutil.exe" (
        set NRFUTIL_PATH="%USERPROFILE%\nrf-command-line-tools\bin\nrfutil.exe"
    ) else (
        echo Warning: nrfutil not found in PATH
    )
)

call "%ALLUSERSPROFILE%\chocolatey\bin\refreshenv.cmd" 2>nul

REM ==========================================
REM Install nRF Connect SDK using sdk-manager
REM ==========================================

echo Installing nRF Connect SDK...
%NRFUTIL_PATH% install sdk-manager --force 2>nul
%NRFUTIL_PATH% install sdk-manager
if %errorLevel% neq 0 (
    echo Error: Failed to install sdk-manager command
    pause
    exit /b 1
)
echo ✓ sdk-manager command installed

%NRFUTIL_PATH% sdk-manager list
echo Installing Nordic Connect SDK %NCS_VERSION%...

%NRFUTIL_PATH% sdk-manager list | findstr /C:"%NCS_VERSION%" | findstr /C:"Installed" >nul
if %errorLevel% equ 0 goto :version_installed
goto :version_not_installed

:version_installed
echo ✓ nRF Connect SDK %NCS_VERSION% already installed
if "%FORCE_REINSTALL%"=="1" goto :force_reinstall
echo Do you want to reinstall %NCS_VERSION%? (y/N):
set /p REINSTALL_CHOICE=
if /i "%REINSTALL_CHOICE%"=="y" goto :reinstall_version
echo Skipping reinstallation of %NCS_VERSION%
set SDK_VERSION=%NCS_VERSION%
echo Installation skipped - %NCS_VERSION% is already installed
pause
exit /b 0

:force_reinstall
echo Force reinstall requested...
goto :reinstall_version

:reinstall_version
echo Reinstalling nRF Connect SDK %NCS_VERSION%...
%NRFUTIL_PATH% sdk-manager install %NCS_VERSION%
if %errorLevel% neq 0 (
    echo Error: Failed to reinstall nRF Connect SDK %NCS_VERSION%
    pause
    exit /b 1
) else (
    set SDK_VERSION=%NCS_VERSION%
    echo ✓ nRF Connect SDK %NCS_VERSION% reinstalled successfully
)
goto :install_complete

:version_not_installed
%NRFUTIL_PATH% sdk-manager install %NCS_VERSION%
if %errorLevel% neq 0 (
    echo Error: Failed to install nRF Connect SDK %NCS_VERSION%
    pause
    exit /b 1
) else (
    set SDK_VERSION=%NCS_VERSION%
)

:install_complete
echo ✓ nRF Connect SDK installed: %SDK_VERSION%

echo Launching toolchain environment...
%NRFUTIL_PATH% sdk-manager toolchain launch --ncs-version %SDK_VERSION% --terminal
if %errorLevel% neq 0 (
    echo Warning: Failed to launch toolchain environment for %SDK_VERSION%
) else (
    echo ✓ Toolchain environment launched for %SDK_VERSION%
)

echo Setting up environment variables...
setx NCS_ROOT "%NCS_ROOT%" /M
setx PATH "%NCS_ROOT%\toolchains\*\bin;%PATH%" /M

(
echo @echo off
echo REM Nordic Connect SDK Environment Setup
echo set NCS_ROOT=%NCS_ROOT%
echo set PATH=%%NCS_ROOT%%\toolchains\*\bin;%%PATH%%
echo echo ✓ Nordic Connect SDK environment loaded
echo echo NCS_ROOT: %%NCS_ROOT%%
echo echo Toolchain: %%NCS_ROOT%%\toolchains
) > "\"%NCS_ROOT%\setup_env.bat\""

copy "\"%NCS_ROOT%\setup_env.bat\"" "%~dp0setup_env.bat" >nul 2>&1
echo ✓ Environment variables set

echo Verifying installation...
%NRFUTIL_PATH% --version >nul 2>&1
if %errorLevel% neq 0 (
    echo Warning: nRF Util verification failed
) else (
    echo ✓ nRF Util verified
)

%NRFUTIL_PATH% sdk-manager --version >nul 2>&1
if %errorLevel% neq 0 (
    echo Warning: sdk-manager verification failed
) else (
    echo ✓ sdk-manager verified
)

where jlink 2>nul
if %errorLevel% neq 0 (
    echo Warning: J-Link Software verification failed
) else (
    echo ✓ J-Link Software verified
)

if exist "%NCS_ROOT%" (
    echo ✓ SDK directory exists: %NCS_ROOT%
) else (
    echo Warning: SDK directory not found at %NCS_ROOT%
)

if exist "%NCS_ROOT%\toolchains" (
    echo ✓ Toolchain directory exists: %NCS_ROOT%\toolchains
) else (
    echo Warning: Toolchain directory not found at %NCS_ROOT%\toolchains
)

echo.
echo ==========================================
echo Installation Complete!
echo ==========================================
echo.
echo Next steps:
echo 1. Complete J-Link installation if prompted
echo 2. Restart your command prompt or run: setup_env.bat
echo 3. Launch toolchain environment:
echo    nrfutil sdk-manager toolchain launch --ncs-version %SDK_VERSION% --terminal
echo 4. Navigate to your project directory
echo 5. Build and flash firmware:
echo    west build -b nrf52832dk_nrf52832 -DCMAKE_BUILD_TYPE=Debug
echo    west flash
echo.
echo Important Notes:
echo - SDK Location: %NCS_ROOT%
echo - Toolchain Location: %NCS_ROOT%\toolchains
echo - Environment setup script: %NCS_ROOT%\setup_env.bat
echo ==========================================
echo.
pause

