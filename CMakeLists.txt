#
# Copyright (c) 2018 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#
cmake_minimum_required(VERSION 3.20.0)

# Add this line to tell the build system to include your overlay file
set(DTC_OVERLAY_FILE app.overlay)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(NONE)

target_include_directories(app PRIVATE inc)
#target_include_directories(app PRIVATE inc/command)
#target_include_directories(app PRIVATE src)

# FILE(GLOB app_sources src/*.c)

# NORDIC SDK APP START
target_sources(app PRIVATE
  src/main.c
  src/packet_parser.c
  src/response_builder.c
  src/terminal_info.c
  src/peripheral_info.c
  src/content_data.c
  src/utils.c
  src/gatt_svc.c
  src/mode_manager.c
  src/storage.c
  src/adc.c
  src/auto_relay_manager.c
  src/command/cmd_handler.c
  src/command/cmd_table.c
  src/command/cmd_charge.c
  src/command/cmd_relay.c
  src/command/cmd_siron.c
  src/command/cmd_maintenance.c
  src/command/cmd_protect.c
  src/command/cmd_imei.c
  src/adc.c
  src/command/cmd_modex.c
  src/pwm.c
)

# NORDIC SDK APP END