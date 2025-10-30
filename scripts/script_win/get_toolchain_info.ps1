# Get toolchain information for a specific NCS version
param(
    [Parameter(Mandatory=$true)]
    [string]$NcsVersion,
    
    [Parameter(Mandatory=$true)]
    [string]$NcsRoot
)

try {
    # Construct the toolchains.json path
    $toolchainsPath = Join-Path $NcsRoot "toolchains\toolchains.json"
    
    if (-not (Test-Path $toolchainsPath)) {
        Write-Error "Toolchains.json not found at: $toolchainsPath"
        exit 1
    }
    
    # Read and parse the toolchains.json file
    $json = Get-Content $toolchainsPath | ConvertFrom-Json
    
    # Find the toolchain for the specified NCS version
    $toolchain = $json.toolchains | Where-Object { $_.ncs_versions -contains $NcsVersion }
    
    if (-not $toolchain) {
        Write-Error "No toolchain found for NCS version: $NcsVersion"
        exit 1
    }
    
    # Extract toolchain information
    $toolchainBundleId = $toolchain.identifier.bundle_id
    $toolchainDir = Join-Path $NcsRoot "toolchains\$toolchainBundleId"
    $armToolchainPath = Join-Path $toolchainDir "opt\zephyr-sdk\arm-zephyr-eabi"
    $toolchainVariant = "zephyr"
    
    # Output the variables in the format expected by the batch script
    Write-Output "TOOLCHAIN_BUNDLE_ID=$toolchainBundleId"
    Write-Output "TOOLCHAIN_DIR=$toolchainDir"
    Write-Output "ARM_TOOLCHAIN_PATH=$armToolchainPath"
    Write-Output "TOOLCHAIN_VARIANT=$toolchainVariant"
    
} catch {
    Write-Error "Failed to get toolchain information: $($_.Exception.Message)"
    exit 1
}
