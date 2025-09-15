#pragma once

#include "terminal_info.h" // Include the definition of the struct
#include <stdint.h>
#include <stddef.h> // For size_t

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the NVS storage system.
 * @return 0 on success, or a negative error code on failure.
 */
int storage_init(void);

/**
 * @brief Saves the entire terminal_info struct to flash.
 *
 * @param info Pointer to the struct containing the data to save.
 * @return 0 on success, or a negative error code on failure.
 */
int storage_save_terminal_info(const terminal_info_t *info);

/**
 * @brief Loads the entire terminal_info struct from flash.
 *
 * @param info Pointer to the struct to be filled with the loaded data.
 * @return 0 on success.
 * @return -ENOENT if the settings have never been saved before (first boot).
 * @return Other negative error codes on failure.
 */
int storage_load_terminal_info(terminal_info_t *info);

#ifdef __cplusplus
}
#endif
