#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- Type Definitions ---

/**
 * @brief Command handler function pointer type
 * @param value Numeric value from command (unused for most commands)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
typedef uint8_t *(*cmd_handler_fn)(int value, uint8_t *rsp_len);

/**
 * @brief Command table entry structure
 */
typedef struct {
    const char *name;        ///< Command name string
    cmd_handler_fn handler;  ///< Command handler function
} command_entry_t;

// --- Public Functions ---

/**
 * @brief Find command entry by name
 * @param cmd_str Command string to search for
 * @return Pointer to command entry or NULL if not found
 */
const command_entry_t *get_command_entry(const char *cmd_str);

/**
 * @brief Get total number of registered commands
 * @return Number of commands in the table
 */
size_t get_command_count(void);

#ifdef __cplusplus
}
#endif

