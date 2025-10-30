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
echo Using official nrfutil sdk-manager method
echo Installing NCS Version: %NCS_VERSION%
echo.
echo Installed Components:
echo - SEGGER J-Link Software %JLINK_VERSION%
echo - nRF Command Line Tools %NRF_TOOLS_VERSION%
echo - Nordic Connect SDK %NCS_VERSION%
echo - Complete toolchain via sdk-manager
echo - Ninja Build System (required for CMake builds)
echo.

REM ==========================================
REM INSTALL NINJA BUILD SYSTEM (PREREQUISITE)
REM ==========================================

echo ==========================================
echo Installing Ninja Build System (Prerequisite)
echo ==========================================

REM Check if Ninja is already installed
where ninja >nul 2>&1
if %errorLevel% equ 0 (
    echo ✓ Ninja is already installed
    ninja --version
) else (
    echo Installing Ninja build system...
    
    REM Download Ninja from GitHub releases
    echo Downloading Ninja v1.11.1...
    powershell -Command "& {[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12; Invoke-WebRequest -Uri 'https://github.com/ninja-build/ninja/releases/download/v1.11.1/ninja-win.zip' -OutFile 'ninja.zip'}"
    
    if exist ninja.zip (
        echo Extracting Ninja...
        powershell -Command "Expand-Archive -Path 'ninja.zip' -DestinationPath 'ninja_temp' -Force"
        
        REM Copy ninja.exe to a directory in PATH
        if exist ninja_temp\ninja.exe (
            REM Try to copy to C:\Windows\System32 (requires admin)
            copy ninja_temp\ninja.exe C:\Windows\System32\ninja.exe >nul 2>&1
            if %errorLevel% equ 0 (
                echo ✓ Ninja installed to System32
            ) else (
                REM Fallback: create a local bin directory and add to PATH
                if not exist "C:\ninja" mkdir "C:\ninja"
                copy ninja_temp\ninja.exe C:\ninja\ninja.exe >nul 2>&1
                if %errorLevel% equ 0 (
                    echo ✓ Ninja installed to C:\ninja
                    echo Adding C:\ninja to PATH...
                    setx PATH "%PATH%;C:\ninja" >nul 2>&1
                    if %errorLevel% equ 0 (
                        echo ✓ C:\ninja added to PATH
                    ) else (
                        echo Warning: Could not add C:\ninja to PATH automatically
                        echo Please add C:\ninja to your PATH manually
                    )
                ) else (
                    echo Error: Could not install Ninja
                )
            )
            
            REM Clean up
            rmdir /s /q ninja_temp >nul 2>&1
            del ninja.zip >nul 2>&1
        ) else (
            echo Error: Failed to extract Ninja
        )
    ) else (
        echo Error: Failed to download Ninja
        echo Please install Ninja manually from: https://github.com/ninja-build/ninja/releases
        echo Or run this script as administrator
        pause
        exit /b 1
    )
)

echo.

REM Check if running as administrator
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo WARNING: Not running as administrator.
    echo Some installations may fail.
    echo Please run this script as administrator for best results.
    pause
)

echo This script will install:
echo - SEGGER J-Link Software %JLINK_VERSION%
echo - SEGGER USB Driver for J-Link
echo - nRF Command Line Tools %NRF_TOOLS_VERSION%
echo - Nordic Connect SDK %NCS_VERSION%
echo - Complete toolchain via sdk-manager
echo.

echo.
echo Checking for already installed components...
set /p confirm="Do you want to proceed? (y/N): "
if /i not "%confirm%"=="y" (
    echo Installation cancelled.
    pause
    exit /b 0
)

echo Starting installation...

REM ==========================================
REM Install Prerequisites
REM ==========================================

echo.
echo ==========================================
echo Installing Prerequisites
echo ==========================================

REM Install Chocolatey if not present
echo Installing Chocolatey package manager...
set CHOCO_PATH=%ALLUSERSPROFILE%\chocolatey\bin\choco.exe
if not exist "%CHOCO_PATH%" (
    echo Installing Chocolatey...
    powershell -Command "Set-ExecutionPolicy Bypass -Scope Process -Force; [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))" 2>nul
    timeout /t 3 /nobreak >nul
)

REM Download and install SEGGER J-Link Software
echo Downloading SEGGER J-Link Software %JLINK_VERSION%...
set JLINK_URL=https://www.segger.com/downloads/jlink/JLink_Windows_%JLINK_VERSION%_x86_64.exe
set JLINK_INSTALLER="%USERPROFILE%\JLink_Windows_%JLINK_VERSION%_x86_64.exe"

echo Downloading J-Link from: %JLINK_URL%
powershell -Command "Invoke-WebRequest -Uri '%JLINK_URL%' -OutFile '%JLINK_INSTALLER%'"
if %errorLevel% neq 0 (
    echo Warning: Failed to download J-Link installer
    echo Please download manually from https://www.segger.com/downloads/jlink/
    echo Continuing with other installations...
) else (
    echo ✓ J-Link installer downloaded
    echo Please run %JLINK_INSTALLER% manually to install J-Link Software
    echo The installer will open automatically...
    start %JLINK_INSTALLER%
)

REM Install nRF Command Line Tools (includes nrfutil)
echo Installing nRF Command Line Tools...

REM Check if nrfutil is already available
where nrfutil >nul 2>&1
if %errorLevel% == 0 (
    echo ✓ nRF Command Line Tools already available
    goto :nrfutil_found
)

REM Try to install via Chocolatey
echo Attempting installation via Chocolatey...
"%CHOCO_PATH%" install -y nrfjprog 2>nul
if %errorLevel% == 0 (
    echo ✓ nRF Command Line Tools installed via Chocolatey
    goto :nrfutil_found
)

REM If Chocolatey fails, try manual download with latest URL
echo Warning: nRF Command Line Tools installation via Chocolatey failed
echo Attempting manual download...

REM Download specific version
set "NRF_TOOLS_URL=https://nsscprodmedia.blob.core.windows.net/prod/software-and-other-downloads/desktop-software/nrf-command-line-tools/sw/versions-%NRF_TOOLS_VERSION%/nrf-command-line-tools-%NRF_TOOLS_VERSION%-win64.zip"
set "NRF_TOOLS_ZIP=%USERPROFILE%\nrf-command-line-tools.zip"

echo Downloading nRF Command Line Tools from: %NRF_TOOLS_URL%
powershell -Command "Invoke-WebRequest -Uri '%NRF_TOOLS_URL%' -OutFile '%NRF_TOOLS_ZIP%'"
if %errorLevel% neq 0 (
    echo Error: Failed to download nRF Command Line Tools
    echo Please download manually from https://www.nordicsemi.com/Products/Development-tools/nrf-command-line-tools
    pause
    exit /b 1
)
echo ✓ Downloaded nRF Command Line Tools

:extract_tools
echo Extracting nRF Command Line Tools...
powershell -Command "Expand-Archive -Path '%NRF_TOOLS_ZIP%' -DestinationPath '%USERPROFILE%\nrf-command-line-tools' -Force"
if %errorLevel% neq 0 (
    echo Warning: Failed to extract nRF Command Line Tools
) else (
    echo ✓ nRF Command Line Tools extracted
    setx PATH "%PATH%;%USERPROFILE%\nrf-command-line-tools\bin" /M
)

:nrfutil_found

REM Set nrfutil path
set NRFUTIL_PATH=nrfutil
where nrfutil >nul 2>&1
if %errorLevel% neq 0 (
    REM Try to find nrfutil in common locations
    if exist "%ProgramFiles%\Nordic Semiconductor\nrf-command-line-tools\bin\nrfutil.exe" (
        set NRFUTIL_PATH="%ProgramFiles%\Nordic Semiconductor\nrf-command-line-tools\bin\nrfutil.exe"
    ) else if exist "%USERPROFILE%\nrf-command-line-tools\bin\nrfutil.exe" (
        set NRFUTIL_PATH="%USERPROFILE%\nrf-command-line-tools\bin\nrfutil.exe"
    ) else (
        echo Warning: nrfutil not found in PATH
        echo Please ensure nRF Command Line Tools are installed correctly
        echo You may need to restart your command prompt after installation
    )
)

REM Refresh environment variables
echo Refreshing environment variables...
call "%ALLUSERSPROFILE%\chocolatey\bin\refreshenv.cmd" 2>nul
if %errorLevel% neq 0 (
    echo Warning: Could not refresh environment variables
    echo You may need to restart your command prompt
)

REM ==========================================
REM Install nRF Connect SDK using sdk-manager
REM ==========================================

echo.
echo ==========================================
echo Installing nRF Connect SDK
echo ==========================================

REM Remove lock on nRF Util installation
echo Removing nRF Util installation lock...
%NRFUTIL_PATH% install sdk-manager --force 2>nul

REM Install nRF Util's sdk-manager command
echo Installing nRF Util sdk-manager command...
%NRFUTIL_PATH% install sdk-manager
if %errorLevel% neq 0 (
    echo Error: Failed to install sdk-manager command
    pause
    exit /b 1
)
echo ✓ sdk-manager command installed

REM List available SDK versions
echo Listing available SDK versions...
%NRFUTIL_PATH% sdk-manager list
if %errorLevel% neq 0 (
    echo Warning: Failed to list available versions
    echo Continuing with latest version...
)

REM Install specific SDK version
echo Installing Nordic Connect SDK %NCS_VERSION%...

REM Check if specific version is already installed
echo Checking for existing SDK installations...
%NRFUTIL_PATH% sdk-manager list > temp_sdk_list.txt 2>&1

REM Check if version is installed using a simpler approach
REM Look for the specific version with "Installed" status
findstr /C:"%NCS_VERSION%" temp_sdk_list.txt | findstr /C:"Installed" >nul
if %errorLevel% equ 0 goto :version_installed
goto :version_not_installed

:version_installed
echo ✓ nRF Connect SDK %NCS_VERSION% already installed
if "%FORCE_REINSTALL%"=="1" goto :force_reinstall
echo.
echo Do you want to reinstall %NCS_VERSION%? (y/N):
set /p REINSTALL_CHOICE=
if /i "%REINSTALL_CHOICE%"=="y" goto :reinstall_version
echo Skipping reinstallation of %NCS_VERSION%
set SDK_VERSION=%NCS_VERSION%
echo.
echo Installation skipped - %NCS_VERSION% is already installed.
echo You can use the existing installation or run with -f flag to force reinstall.
echo.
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
    echo Please check your internet connection and try again
    echo You can manually install with: nrfutil sdk-manager install %NCS_VERSION%
    pause
    exit /b 1
) else (
    set SDK_VERSION=%NCS_VERSION%
    echo ✓ nRF Connect SDK %NCS_VERSION% reinstalled successfully
)
goto :install_complete

:version_not_installed
echo Installing nRF Connect SDK %NCS_VERSION%...
%NRFUTIL_PATH% sdk-manager install %NCS_VERSION%
if %errorLevel% neq 0 (
    echo Error: Failed to install nRF Connect SDK %NCS_VERSION%
    echo Please check your internet connection and try again
    echo You can manually install with: nrfutil sdk-manager install %NCS_VERSION%
    pause
    exit /b 1
) else (
    set SDK_VERSION=%NCS_VERSION%
)

:install_complete
echo ✓ nRF Connect SDK installed: %SDK_VERSION%

REM Clean up temporary file
if exist temp_sdk_list.txt del temp_sdk_list.txt

REM ==========================================
REM Launch Toolchain Environment
REM ==========================================

echo.
echo ==========================================
echo Setting Up Toolchain Environment
echo ==========================================

REM Launch toolchain environment for installed version
echo Launching toolchain environment...
%NRFUTIL_PATH% sdk-manager toolchain launch --ncs-version %SDK_VERSION% --terminal
if %errorLevel% neq 0 (
    echo Warning: Failed to launch toolchain environment for %SDK_VERSION%
    echo You can manually launch it with: nrfutil sdk-manager toolchain launch --ncs-version %SDK_VERSION% --terminal
) else (
    echo ✓ Toolchain environment launched for %SDK_VERSION%
)

REM Use configured SDK installation path
echo ✓ SDK installed at: %NCS_ROOT%
echo ✓ Toolchain installed at: %NCS_ROOT%\toolchains

REM ==========================================
REM Set Up Environment Variables
REM ==========================================

echo.
echo ==========================================
echo Setting Up Environment Variables
echo ==========================================

REM Set environment variables for nrfutil sdk-manager
echo Setting up environment variables...
setx NCS_ROOT "%NCS_ROOT%" /M
setx PATH "%NCS_ROOT%\toolchains\*\bin;%PATH%" /M

REM Create environment setup script
echo Creating environment setup script...
(
echo @echo off
echo REM Nordic Connect SDK Environment Setup
echo set NCS_ROOT=%NCS_ROOT%
echo set PATH=%%NCS_ROOT%%\toolchains\*\bin;%%PATH%%
echo echo ✓ Nordic Connect SDK environment loaded
echo echo NCS_ROOT: %%NCS_ROOT%%
echo echo Toolchain: %%NCS_ROOT%%\toolchains
) > "\"%NCS_ROOT%\setup_env.bat\""

REM Copy to project root for easy access
copy "\"%NCS_ROOT%\setup_env.bat\"" "%~dp0setup_env.bat" >nul 2>&1

echo ✓ Environment variables set
echo ✓ Environment setup script created

REM ==========================================
REM Verify Installation
REM ==========================================

echo.
echo ==========================================
echo Verifying Installation
echo ==========================================

REM Verify nRF Util
echo Verifying nRF Util...
%NRFUTIL_PATH% --version
if %errorLevel% neq 0 (
    echo Warning: nRF Util verification failed
    echo Please ensure nRF Command Line Tools are installed correctly
) else (
    echo ✓ nRF Util verified
)

REM Verify sdk-manager
echo Verifying sdk-manager...
%NRFUTIL_PATH% sdk-manager --version
if %errorLevel% neq 0 (
    echo Warning: sdk-manager verification failed
) else (
    echo ✓ sdk-manager verified
)

REM Verify J-Link Software
echo Verifying J-Link Software...
where jlink 2>nul
if %errorLevel% neq 0 (
    echo Warning: J-Link Software verification failed
) else (
    echo ✓ J-Link Software verified
)

REM Verify SDK installation
echo Verifying SDK installation...
if exist "%NCS_ROOT%" (
    echo ✓ SDK directory exists: %NCS_ROOT%
) else (
    echo Warning: SDK directory not found at %NCS_ROOT%
)

REM Check for actual SDK installation
if exist "%NCS_ROOT%\v%NCS_VERSION%" (
    echo ✓ SDK version %NCS_VERSION% directory exists: %NCS_ROOT%\v%NCS_VERSION%
) else (
    echo Warning: SDK version %NCS_VERSION% directory not found at %NCS_ROOT%\v%NCS_VERSION%
)

if exist "%NCS_ROOT%\toolchains" (
    echo ✓ Toolchain directory exists: %NCS_ROOT%\toolchains
) else (
    echo Warning: Toolchain directory not found at %NCS_ROOT%\toolchains
)

REM ==========================================
REM Installation Complete
REM ==========================================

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
echo For nRF52840:
echo    west build -b nrf52840dk_nrf52840 -DCMAKE_BUILD_TYPE=Debug
echo    west flash
echo.
echo Important Notes:
echo - If nrfutil is not found, ensure nRF Command Line Tools are installed
echo - J-Link installer may need manual completion
echo - SDK Location: %NCS_ROOT%
echo - Toolchain Location: %NCS_ROOT%\toolchains
echo - Environment setup script: %NCS_ROOT%\setup_env.bat
echo ==========================================
echo.
pause

