# Auto-Guard Firmware - Toolchain List Script
# Lists available NCS versions and their associated toolchains

param(
    [string]$NcsRoot = "C:\ncs"
)

Write-Host "=========================================="
Write-Host "Auto-Guard Firmware - Available Versions"
Write-Host "=========================================="
Write-Host ""

# List NCS versions
Write-Host "Available NCS Versions:"
Write-Host "========================"
$ncsVersions = Get-ChildItem "$NcsRoot\v*" -Directory | Sort-Object Name
foreach ($version in $ncsVersions) {
    Write-Host "  $($version.Name)"
}

Write-Host ""
Write-Host "Available Toolchains for each NCS version:"
Write-Host "=========================================="

# Read toolchains.json
$ToolchainsJsonPath = Join-Path $NcsRoot "toolchains\toolchains.json"

if (-not (Test-Path $ToolchainsJsonPath)) {
    Write-Error "toolchains.json not found at $ToolchainsJsonPath"
    exit 1
}

try {
    $ToolchainsData = Get-Content $ToolchainsJsonPath -Raw | ConvertFrom-Json
} catch {
    Write-Error "Failed to parse toolchains.json: $_"
    exit 1
}

# Display toolchain information
foreach ($toolchain in $ToolchainsData.toolchains) {
    foreach ($ncsVersion in $toolchain.ncs_versions) {
        Write-Host ""
        Write-Host "NCS $ncsVersion :"
        Write-Host "  - Bundle ID: $($toolchain.identifier.bundle_id)"
        Write-Host "  - Toolchain Path: $NcsRoot\toolchains\$($toolchain.identifier.bundle_id)"
        
        # Check if ARM toolchain exists
        $ArmToolchainPaths = @(
            "$NcsRoot\toolchains\$($toolchain.identifier.bundle_id)\opt\zephyr-sdk\arm-zephyr-eabi"
            "$NcsRoot\toolchains\$($toolchain.identifier.bundle_id)\usr\local\zephyr-sdk\arm-zephyr-eabi"
            "$NcsRoot\toolchains\$($toolchain.identifier.bundle_id)\arm-zephyr-eabi"
        )
        
        $ArmToolchainFound = $false
        foreach ($path in $ArmToolchainPaths) {
            if (Test-Path $path) {
                Write-Host "  - ARM Toolchain: $path"
                $ArmToolchainFound = $true
                break
            }
        }
        
        if (-not $ArmToolchainFound) {
            Write-Host "  - ARM Toolchain: Not found"
        }
    }
}

Write-Host ""
Write-Host "=========================================="
Write-Host "Usage Examples:"
Write-Host "=========================================="
Write-Host ""
Write-Host "To build with specific NCS version (toolchain auto-detected):"
Write-Host "  build.bat nrf52832dk debug build v2.9.2"
Write-Host "  build.bat nrf52840dk release flash v2.9.2"
Write-Host ""
Write-Host "To set up environment manually:"
Write-Host "  setup_env.bat v2.9.2"
Write-Host ""
Write-Host "=========================================="
