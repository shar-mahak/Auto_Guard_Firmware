# Auto-Guard Firmware v3.0

## 1. Project Overview

Auto-Guard Firmware v3.0 is a Nordic nRF52832-based embedded firmware designed for security and monitoring applications. The firmware provides:

- **Bluetooth Low Energy (BLE) Communication**: Secure BLE peripheral with custom GATT services
- **Command Processing**: Real-time command handling for device control
- **Hardware Management**: ADC, PWM, and GPIO control for various peripherals
- **Over-the-Air (OTA) Updates**: MCUboot integration for secure firmware updates
- **Data Logging**: Comprehensive logging and monitoring capabilities

### Key Features:
- BLE device name: `WEWARE_AG3.0`
- Secure pairing with MITM protection
- Command-based control system
- Real-time sensor data collection
- Watchdog timer for system reliability
- Flash-based storage for persistent data

## 2. Prerequisites and Installation

### Prerequisites:
- Windows 10/11 (64-bit)
- Nordic nRF52832 Development Kit (nRF52DK)
- USB cable for programming and debugging
- nRF Connect for Desktop (optional, for BLE testing)
- Ninja Build System (automatically installed with NCS)

### Installation Steps:

#### Step 1: Install Nordic Connect SDK
```bash
# Install NCS v2.9.2 (recommended)
.\make.bat install -n v2.9.2

# Or install latest version
.\make.bat install
```

#### Step 2: Launch Development Environment
```bash
# Launch terminal with NCS environment
.\make.bat launch -n v2.9.2
```

#### Step 3: Build Firmware
```bash
# Regular build (incremental)
.\make.bat build

# Clean build (fresh start)
.\make.bat build -c

# Pristine build (complete rebuild)
.\make.bat build -p

# Build with west update
.\make.bat build -u
```

#### Step 4: Flash Firmware
```bash
# Build and flash
.\make.bat flash

# Flash only (if build exists)
.\make.bat flashonly

# Erase device
.\make.bat erase
```

### Available Commands:

| Command | Description | Options |
|---------|-------------|---------|
| `install` | Install NCS and toolchains | `-n VERSION`, `-f` (force) |
| `launch` | Launch NCS terminal | `-n VERSION` |
| `build` | Build firmware | `-b BOARD`, `-t TYPE`, `-n VERSION`, `-u`, `-c`, `-p` |
| `flash` | Build and flash | `-b BOARD`, `-t TYPE`, `-n VERSION`, `-u` |
| `flashonly` | Flash existing build | `-b BOARD`, `-t TYPE`, `-n VERSION` |
| `erase` | Erase device | `-b BOARD`, `-n VERSION` |
| `clean` | Clean build artifacts | - |
| `list` | List available toolchains | - |

### Build Options:
- `-b BOARD`: Target board (default: nrf52dk/nrf52832)
- `-t TYPE`: Build type: debug, release (default: debug)
- `-n VERSION`: NCS version (default: v2.9.2)
- `-u`: Force west workspace update
- `-c`: Force clean build
- `-p`: Force pristine build (complete rebuild)

## 3. Contact Information

### Primary Contact:
- **Project Lead**: [Your Name]
- **Email**: [your.email@company.com]
- **Phone**: [Your Phone Number]

### Secondary Contact:
- **Technical Support**: [Support Email]
- **Development Team**: [Team Email]
- **Emergency Contact**: [Emergency Phone]

## 4. Useful Links

### Documentation:
- [Nordic Connect SDK Documentation](https://developer.nordicsemi.com/nRF_Connect_SDK/doc/latest/nrf/index.html)
- [Zephyr RTOS Documentation](https://docs.zephyrproject.org/latest/)
- [nRF52832 Product Page](https://www.nordicsemi.com/Products/nRF52832)
- [MCUboot Documentation](https://docs.mcuboot.com/)

### Development Tools:
- [nRF Connect for Desktop](https://www.nordicsemi.com/Software-and-tools/Development-Tools/nRF-Connect-for-desktop)
- [nRF Command Line Tools](https://www.nordicsemi.com/Software-and-tools/Development-Tools/nRF-Command-Line-Tools)
- [nRF Connect SDK](https://github.com/nrfconnect/sdk-nrf)

### Hardware:
- [nRF52DK User Guide](https://infocenter.nordicsemi.com/pdf/nRF52_DK_User_Guide_v1.4.pdf)
- [nRF52832 Datasheet](https://infocenter.nordicsemi.com/pdf/nRF52832_PS_v1.4.pdf)

### BLE Testing:
- [nRF Connect Mobile App](https://www.nordicsemi.com/Software-and-tools/Development-Tools/nRF-Connect-for-mobile)
- [BLE Scanner Apps](https://play.google.com/store/apps/details?id=com.macdom.ble.blescanner)

## 5. Known Issues

### Build Issues:
1. **"west command not found"**: Run `.\make.bat launch` first to get proper environment
2. **Build skipping**: Use `.\make.bat build -c` for clean build or `.\make.bat build -p` for pristine build
3. **Toolchain not found**: Ensure NCS is properly installed with `.\make.bat install`
4. **"ninja: error: loading 'build.ninja'"**: Ninja build system missing, reinstall with `.\make.bat install`

### Flash Issues:
1. **Device not found**: Ensure nRF52DK is connected and drivers are installed
2. **Flash fails**: Try `.\make.bat erase` first, then `.\make.bat flash`
3. **Permission denied**: Run terminal as administrator

### BLE Issues:
1. **Device not discoverable**: Check if BLE is enabled in device settings
2. **Connection fails**: Ensure device is in range and not already connected
3. **Pairing issues**: Device requires secure pairing with passkey

### Development Issues:
1. **Code changes not reflected**: Use `.\make.bat build -c` to force clean build
2. **Logs not visible**: Use `.\make.bat serial` to open serial terminal
3. **Build takes too long**: Use regular `.\make.bat build` for incremental builds

### Environment Issues:
1. **NCS version mismatch**: Use `.\make.bat launch -n v2.9.2` to specify version
2. **Path issues**: Ensure no spaces in project path
3. **Antivirus interference**: Add project folder to antivirus exclusions

### Troubleshooting:
- Check `build\zephyr\zephyr.hex` exists after build
- Verify `merged.hex` is created for flashing
- Use `.\make.bat list` to see available toolchains
- Check Windows Event Viewer for driver issues
- **Ninja missing**: Run `.\make.bat install` to reinstall with Ninja
- **CMake errors**: Ensure all prerequisites are installed correctly

---

**Note**: This firmware is designed for WeWare AG v3.0 devices. Ensure compatibility before deployment.

**Version**: 3.0  
**Last Updated**: October 2025  
**NCS Version**: v2.9.2 (recommended)
