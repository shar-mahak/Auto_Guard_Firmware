#pragma once

#include <stdint.h>

typedef uint8_t *(*cmd_handler_fn)(int value, uint8_t *rsp_len);

typedef struct {
    const char *name;
    cmd_handler_fn handler;
} command_entry_t;


/**
 * @brief Searched the command table by command name, to find appropriate command entry  
 * 
 * @param cmd_str Pointer to a NULL terminated string containing a command name e.g, CHARGEON, CHARGEOFF, etc...
 * 
 * @return Pointer to a constant command_entry_t struct matching the command name,
 *         or NULL if no matching entry is found.
 */
const command_entry_t *get_command_entry(const char *cmd_str);

