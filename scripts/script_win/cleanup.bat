@echo off
REM Auto-Guard Firmware Cleanup Script
REM This script cleans up build artifacts and temporary files

setlocal

echo ==========================================
echo Auto-Guard Firmware Cleanup Script
echo ==========================================

REM Clean build directory
if exist "build" (
    echo Removing build directory...
    rmdir /s /q "build"
    echo Build directory removed
) else (
    echo No build directory found
)

REM Clean west workspace artifacts
if exist ".west" (
    echo Removing west workspace artifacts...
    rmdir /s /q ".west"
    echo West workspace artifacts removed
) else (
    echo No west workspace artifacts found
)

REM Clean any temporary files
if exist "*.tmp" (
    echo Removing temporary files...
    del /q "*.tmp"
    echo Temporary files removed
) else (
    echo No temporary files found
)

REM Clean any backup files
if exist "*.bak" (
    echo Removing backup files...
    del /q "*.bak"
    echo Backup files removed
) else (
    echo No backup files found
)

REM Clean any log files
if exist "*.log" (
    echo Removing log files...
    del /q "*.log"
    echo Log files removed
) else (
    echo No log files found
)

echo.
echo ==========================================
echo Cleanup completed successfully!
echo ==========================================
echo.
echo Cleaned:
echo   - Build directory (build/)
echo   - West workspace artifacts (.west/)
echo   - Temporary files (*.tmp)
echo   - Backup files (*.bak)
echo   - Log files (*.log)
echo.
echo Your source code remains untouched.
echo.
pause
