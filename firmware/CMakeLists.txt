#
# Copyright (c) 2018 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
cmake_minimum_required(VERSION 3.20.0)

# Add this line to tell the build system to include your overlay file
set(DTC_OVERLAY_FILE app.overlay)

# Set MCUboot signature key file to use the key from firmware directory
set(CONFIG_MCUBOOT_SIGNATURE_KEY_FILE "${CMAKE_CURRENT_SOURCE_DIR}/weware_ag3.0_private_key.pem")

# Also set the sysbuild key file path
set(SB_CONFIG_BOOT_SIGNATURE_KEY_FILE "${CMAKE_CURRENT_SOURCE_DIR}/weware_ag3.0_private_key.pem")

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(NONE)

target_include_directories(app PRIVATE inc)

# NORDIC SDK APP START
target_sources(app PRIVATE
  # Main application entry point
  src/main.c
  
  # Core application files
  src/core/device_manager.c
  src/core/terminal_info.c
  src/core/peripheral_info.c
  
  # Communication modules
  src/communication/ble_manager.c
  src/communication/packet_parser.c
  src/communication/response_builder.c
  src/communication/gatt_svc.c
  
  # Hardware abstraction
  src/hardware/adc.c
  src/hardware/pwm.c
  src/hardware/watchdog.c
  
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
)

# NORDIC SDK APP END