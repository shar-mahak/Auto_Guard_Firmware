# Firmware Versioning System

Simple versioning system for Auto-Guard firmware with manual version updates.

---

## Version Format

**Format**: `MAJOR.MINOR.PATCH` (e.g., `3.0.0`)

- **MAJOR**: Major version number
- **MINOR**: Minor version number  
- **PATCH**: Patch version number

---

## How to Update Version

### For Each Release:

1. **Edit `firmware/inc/core/version.h`** (that's it - only update the strings!):
   ```c
   #define FIRMWARE_VERSION_STRING "3.1.0"  // Update this
   #define HARDWARE_VERSION_STRING "3.0.0"  // Update if hardware changed
   ```
   
   **Note**: MAJOR, MINOR, PATCH are automatically extracted from the version string by CMake. No need to update them manually!

2. **Build and flash**:
   ```bash
   make.bat build
   make.bat flash
   ```

**Note**: MCUboot version is automatically calculated from `version.h` during build. No manual calculation needed!

---

## Version Access

The version is automatically exposed in:

1. **BLE GATT Device Info Service**: `FW_3.0.0` / `HW_3.0.0`
2. **Health Response Packets**: Compact byte format (e.g., `0x30` for 3.0)
3. **GETINFO Command**: Included in status response (e.g., `V30`)
4. **Status Logs**: Printed during startup

### In Code:

```c
#include "core/version.h"

// Get version strings
const char* fw_ver = firmware_version_get_string();        // "3.0.0"
const char* hw_ver = hardware_version_get_string();        // "3.0.0"
const char* fw_prefixed = firmware_version_get_string_prefixed(); // "FW_3.0.0"

// Get compact byte (for binary protocols)
uint8_t fw_compact = firmware_version_get_compact();     // 0x30 (for 3.0)
```

---

## MCUboot Version for OTA

MCUboot uses a 32-bit encoded version for OTA updates. This is **automatically calculated** from `version.h` during the build process.

**No manual calculation needed!** Just update `version.h` and the MCUboot version is calculated automatically.

| Firmware Version | MCUboot Value (Decimal) | MCUboot Value (Hex) |
|------------------|------------------------|---------------------|
| 3.0.0            | 50331648               | 0x03000000         |
| 3.0.1            | 50331904               | 0x03000100         |
| 3.1.0            | 50397184               | 0x03010000         |
| 4.0.0            | 67108864               | 0x04000000         |

**Formula** (automatically applied): `MAJOR * 16777216 + MINOR * 65536 + PATCH * 256`

---

## Example Release Workflow

```bash
# 1. Edit firmware/inc/core/version.h
#    Change: #define FIRMWARE_VERSION_STRING "3.1.0"
#    That's it! MAJOR, MINOR, PATCH are automatically extracted

# 2. Build (MCUboot version is automatically calculated)
make.bat build
#    Output will show:
#    -- Firmware Version: 3.1.0 (extracted from version.h)
#    -- MCUboot Image Version: 50397184 (0x03010000)

# 3. Flash and test
make.bat flash

# 4. Verify version
#    Send GETINFO command, check logs for version
```

---

**Document Version**: 1.0  
**Firmware Version**: 3.0.0
