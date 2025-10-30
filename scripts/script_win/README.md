# Auto-Guard Firmware Scripts

This folder contains essential scripts for building and managing the Auto-Guard Firmware project.

## 🚀 Quick Start - Master Control Script

**Use the master control script for easy command-line operations:**

```cmd
# Show all available commands
.\make.bat help

# Install everything (default version)
.\make.bat install

# Install specific version
.\make.bat install -n v2.9.2

# Build firmware
.\make.bat build

# Flash to device
.\make.bat flash

# Clean build artifacts
.\make.bat clean

# List available toolchains
.\make.bat list
```

## Scripts Overview

### 🔧 **build_final.bat** - Main Build Script
The primary script for building the firmware. This script:
- Auto-detects toolchain from `toolchains.json`
- Sets up the correct environment variables
- Builds the firmware with proper CMake configuration
- Supports build, flash, and erase actions

**Usage:**
```cmd
# Basic build
scripts\build_final.bat

# Build with specific options
scripts\build_final.bat -b nrf52dk/nrf52832 -t debug -a build -n v2.9.2

# Flash the device
scripts\build_final.bat -a flash

# Show help
scripts\build_final.bat -h
```

**Prerequisites:**
- Run from terminal launched with: `nrfutil sdk-manager toolchain launch --ncs-version v2.9.2 --terminal`

### 📦 **install_ncs_windows.bat** - Installation Script
Installs Nordic Connect SDK (NCS) and required toolchains on Windows.

**Usage:**
```cmd
scripts\install_ncs_windows.bat
```

### 🧹 **cleanup.bat** - Cleanup Script
Removes build artifacts, temporary files, and workspace data.

**Usage:**
```cmd
scripts\cleanup.bat
```

**Cleans:**
- Build directory (`build/`)
- West workspace artifacts (`.west/`)
- Temporary files (`*.tmp`)
- Backup files (`*.bak`)
- Log files (`*.log`)

### 📋 **list_toolchains.ps1** - Toolchain Listing Script
Lists available NCS versions and toolchain information.

**Usage:**
```powershell
powershell -ExecutionPolicy Bypass -File "scripts\list_toolchains.ps1"
```

### 🔍 **get_toolchain_info.ps1** - Toolchain Detection Script
Internal script used by `build_final.bat` to detect toolchain information from `toolchains.json`.

## Quick Start

1. **Install NCS:**
   ```cmd
   scripts\install_ncs_windows.bat
   ```

2. **Launch proper terminal:**
   ```cmd
   nrfutil sdk-manager toolchain launch --ncs-version v2.9.2 --terminal
   ```

3. **Build firmware:**
   ```cmd
   scripts\build_final.bat
   ```

4. **Clean up when done:**
   ```cmd
   scripts\cleanup.bat
   ```

## Notes

- All scripts are designed for Windows environments
- The build script requires a terminal launched with `nrfutil`
- Toolchain detection is automatic based on `toolchains.json`
- Environment variables are set automatically by the build script
