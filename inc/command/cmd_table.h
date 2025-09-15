#pragma once

#include <stdint.h>

typedef uint8_t *(*cmd_handler_fn)(int value, uint8_t *rsp_len);

typedef struct {
    const char *name;
    cmd_handler_fn handler;
} command_entry_t;

const command_entry_t *get_command_entry(const char *cmd_str);

