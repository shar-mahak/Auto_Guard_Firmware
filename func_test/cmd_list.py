

command_list = (
    # Device control commands
    "CHARGEON",         # 0
    "CHARGEOFF",        # 1
    "RELAYON",          # 2
    "RELAYOFF",         # 3
    "SRNON",            # 4
    "SRNOFF",           # 5

    # Legacy mode commands
    "MAINTENANCEON",    # 6
    "MAINTENANCEOFF",   # 7
    "PROTECTON",        # 8
    "PROTECTOFF",       # 9

    # MAC address commands
    "SETMAC",           # 10
    "GETMAC",           # 11

    # Mode configuration commands
    "SETMODEMANUAL",    # 12
    "SETMODEAUTOMATIC"  # 13
    "SETMODESERVICE",   # 14

    # BLE Security configuration commands
    "SETBLEPASSKEY",    # 15
    "SETBLESEC",        # 16

    # Auto relay configuration commands
    "SETRELAY3X",       # 17
    "SETRELAYBLE",      # 18
    "SETRELAYSIM",      # 19

    # Info log command
    "GETINFO"           # 20
)

response_list = (
    "IGN ON OK",                # 0
    "IGN OFF OK",               # 1
    "SRN OFF OK",               # 2
    "SRN ON OK",                # 3
    "THEFT ON OK",              # 4
    "THEFT OFF OK",             # 5
    "MAIN ON OK",               # 6
    "MAIN OFF OK",              # 7
    "SNZ ON OK",                # 8
    "SNZ OFF OK",               # 9
    "CNA:MAIN_ON",              # 10
    "CHARGE_ON!!",              # 11
    "CHARGE_OFF!",              # 12
    "CNA:CRG_OFF",              # 13
    "CNA:RELAYON",              # 14
    "SOK:RELAYON",              # 15
    "CNA:BATTOFF",              # 16
    "IMEI OK",                  # 17
    "IMEI ERR",                 # 18
    "MAC OK",                   # 19
    "MAC ERR",                  # 20
    "MODE_MANUAL SET",          # 21
    "MODE_AUTOMATIC SET",       # 22
    "MODE_SERVICE SET",         # 23
    "CONFIG OK",                # 24
    "CONFIG ERR",               # 25
    "BLE CONFIG OK",            # 26
    "BLE CONFIG ERR",           # 27
    "AUTO RELAY OK",            # 28
    "AUTO RELAY ERR",           # 29
    # NULL                        # 30
)


"""
MODES
0 -> MANUAL
1 -> AUTOMATIC
2 -> SERVICE
3 -> UNDEFINED

cmd_lib:
cmd_lib[0] -> Mode 0
cmd_lib[1] -> Mode 1
cmd_lib[2] -> Mode 2

For mode 'm' the list of indexes of responses are given in the order of occurance
of command in command_list.
"""
cmd_lib = {
    0 : (11, 12,  1, ),
    1 : (11, 12,  1, ),
    2 : (10, 10, 10, 10, ),
    3 : (16, 16, 14, )
}

command_response_list = {
    "CHARGEON": ["CHARGE_ON!!",	"CHARGE_ON!!", "CNA:MAIN_ON", "UNDEFINED"],
    "CHARGEOFF": ["CHARGE_OFF!", "CHARGE_OFF!", "CNA:MAIN_ON", "UNDEFINED"],
    "RELAYON": ["IGN OFF OK", "IGN OFF OK", "CNA:MAIN_ON", "CNA:RELAYON"],
    "RELAYOFF": ["IGN OFF OK", "IGN OFF OK", "CNA:MAIN_ON", "CNA:BATTOFF"],
    "SRNON": ["SRN ON OK", "SRN ON OK", "CNA:MAIN_ON", "CNA:MAIN_ON"],
    "SRNOFF": ["SRN OFF OK", "SRN OFF OK", "CNA:MAIN_ON", "CNA:MAIN_ON"],
    "MAINTENANCEON": ["BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK"],
    "MAINTENANCEOFF": ["MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET"],
    "PROTECTON": ["MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET",	"MODE_AUTOMATIC SET"],
    "PROTECTOFF": ["MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET",	"MODE_MANUAL SET"],
    "SETMAC": [],
    "GETMAC": [],
    "SETMODEMANUAL": ["MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET", "MODE_MANUAL SET"],
    "SETMODEAUTOMATIC": ["MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET", "MODE_AUTOMATIC SET"],
    "SETMODESERVICE": ["BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK", "BLE CONFIG OK"],
    "SETBLEPASSKEY": [],
    "SETBLESEC": [],
    "SETRELAY3X": [],
    "SETRELAYBLE": [],
    "SETRELAYSIM": [],
    "INFOLOG": []
}