#
# Copyright (c) 2018 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
cmake_minimum_required(VERSION 3.20.0)

# Add this line to tell the build system to include your overlay file
set(DTC_OVERLAY_FILE app.overlay)

# =============================================================================
# FIRMWARE VERSION CONFIGURATION
# =============================================================================
# Version is defined in firmware/inc/core/version.h
# When releasing, just update FIRMWARE_VERSION_STRING (e.g., "3.1.0")
# MAJOR, MINOR, PATCH are automatically extracted from the version string

# Read version strings from version.h (in firmware root)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/version.h" VERSION_H_CONTENT)
foreach(line ${VERSION_H_CONTENT})
    if(line MATCHES "^#define FIRMWARE_VERSION_STRING \"([0-9]+)\\.([0-9]+)\\.([0-9]+)\"")
        set(FW_MAJOR ${CMAKE_MATCH_1})
        set(FW_MINOR ${CMAKE_MATCH_2})
        set(FW_PATCH ${CMAKE_MATCH_3})
    endif()
    if(line MATCHES "^#define HARDWARE_VERSION_STRING \"([0-9]+)\\.([0-9]+)\\.([0-9]+)\"")
        set(HW_MAJOR ${CMAKE_MATCH_1})
        set(HW_MINOR ${CMAKE_MATCH_2})
        set(HW_PATCH ${CMAKE_MATCH_3})
    endif()
endforeach()

# if version not extracted raise an error
if(NOT DEFINED FW_MAJOR)
    message(FATAL_ERROR "Failed to extract firmware version 'major' from version.h")
endif()
if(NOT DEFINED FW_MINOR)
    message(FATAL_ERROR "Failed to extract firmware version 'minor' from version.h")
endif()
if(NOT DEFINED FW_PATCH)
    message(FATAL_ERROR "Failed to extract firmware version 'patch' from version.h")
endif()

if(NOT DEFINED HW_MAJOR)
    message(FATAL_ERROR "Failed to extract hardware version 'major' from version.h")
endif()
if(NOT DEFINED HW_MINOR)
    message(FATAL_ERROR "Failed to extract hardware version 'minor' from version.h")
endif()
if(NOT DEFINED HW_PATCH)
    message(FATAL_ERROR "Failed to extract hardware version 'patch' from version.h")
endif()

# Calculate MCUboot image version: (MAJOR<<24) | (MINOR<<16) | (PATCH<<8)
# Formula: MAJOR*16777216 + MINOR*65536 + PATCH*256
math(EXPR MCUBOOT_VERSION_VALUE
     "${FW_MAJOR} * 16777216 + ${FW_MINOR} * 65536 + ${FW_PATCH} * 256"
     OUTPUT_FORMAT DECIMAL)

# Set MCUboot version for sysbuild
set(SB_CONFIG_MCUBOOT_IMGTOOL_SIGN_VERSION ${MCUBOOT_VERSION_VALUE} CACHE STRING "MCUboot image version")

# Pass version components as compile definitions (so version.h can use them)
add_compile_definitions(
    FIRMWARE_VERSION_MAJOR=${FW_MAJOR}
    FIRMWARE_VERSION_MINOR=${FW_MINOR}
    FIRMWARE_VERSION_PATCH=${FW_PATCH}
    HARDWARE_VERSION_MAJOR=${HW_MAJOR}
    HARDWARE_VERSION_MINOR=${HW_MINOR}
    HARDWARE_VERSION_PATCH=${HW_PATCH}
)

# Log version information
message(STATUS "Firmware Version: ${FW_MAJOR}.${FW_MINOR}.${FW_PATCH} (extracted from version.h)")
message(STATUS "Hardware Version: ${HW_MAJOR}.${HW_MINOR}.${HW_PATCH} (extracted from version.h)")
message(STATUS "MCUboot Image Version: ${MCUBOOT_VERSION_VALUE} (0x${MCUBOOT_VERSION_VALUE})")

# MCUboot signature key file is handled by sysbuild.conf

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(NONE)

target_include_directories(app PRIVATE inc ${CMAKE_CURRENT_SOURCE_DIR})

# NORDIC SDK APP START
target_sources(app PRIVATE
  # Main application entry point
  src/main.c
  
  # Core application files
  src/core/device_manager.c
  src/core/terminal_info.c
  src/core/peripheral_info.c
  src/core/version_api.c
  
  # Communication modules
  src/communication/ble_manager.c
  src/communication/packet_parser.c
  src/communication/response_builder.c
  src/communication/gatt_svc.c
  
  # Hardware abstraction
  src/hardware/adc.c
  src/hardware/pwm.c
  src/hardware/watchdog.c
  src/hardware/led_manager.c
  
  # Management modules
  src/management/event_notify_manager.c
  src/management/relay_manager.c
  src/management/siren_manager.c
  src/management/storage.c
  
  # Utility modules
  src/utils/utils.c
  src/utils/input_validation.c
  src/utils/content_data.c
  
  # Command handlers
  src/command/cmd_handler.c
  src/command/cmd_table.c
  src/command/cmd_charge.c
  src/command/cmd_relay.c
  src/command/cmd_siron.c
  src/command/cmd_mac.c
  src/command/cmd_config.c
  src/command/cmd_system.c
)

# NORDIC SDK APP END