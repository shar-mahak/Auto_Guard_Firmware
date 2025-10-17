#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// GENERIC STORAGE API
// ============================================================================

/**
 * @brief Storage key type - modules should define their own key ranges
 */
typedef uint16_t storage_key_t;

/**
 * @brief Storage operation result
 */
typedef enum {
    STORAGE_SUCCESS = 0,           /**< Operation successful */
    STORAGE_ERROR_INVALID_PARAM = -1,  /**< Invalid parameter */
    STORAGE_ERROR_NOT_INITIALIZED = -2, /**< Storage not initialized */
    STORAGE_ERROR_WRITE_FAILED = -3,    /**< Write operation failed */
    STORAGE_ERROR_READ_FAILED = -4,     /**< Read operation failed */
    STORAGE_ERROR_VERIFY_FAILED = -5,   /**< Data verification failed */
    STORAGE_ERROR_NOT_FOUND = -6,       /**< Key not found */
    STORAGE_ERROR_CORRUPTED = -7,       /**< Data corruption detected */
    STORAGE_ERROR_NO_SPACE = -8,        /**< No space available */
    STORAGE_ERROR_IO = -9               /**< I/O error */
} storage_result_t;

/**
 * @brief Storage statistics
 */
typedef struct {
    uint32_t total_sectors;        /**< Total number of sectors */
    uint32_t used_sectors;         /**< Number of used sectors */
    uint32_t free_sectors;         /**< Number of free sectors */
    uint32_t sector_size;          /**< Size of each sector in bytes */
    uint32_t total_keys;           /**< Total number of stored keys */
    uint32_t write_count;          /**< Total write operations */
    uint32_t read_count;           /**< Total read operations */
    uint32_t error_count;          /**< Total error count */
} storage_stats_t;

// ============================================================================
// CORE STORAGE FUNCTIONS
// ============================================================================

/**
 * @brief Initialize the NVS storage system
 * 
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_init(void);

/**
 * @brief Deinitialize the storage system
 * 
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_deinit(void);

/**
 * @brief Check if storage is initialized and ready
 * 
 * @return true if initialized, false otherwise
 */
bool storage_is_ready(void);

/**
 * @brief Get storage statistics
 * 
 * @param stats Pointer to storage_stats_t structure to fill
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_get_stats(storage_stats_t *stats);

// ============================================================================
// GENERIC DATA STORAGE FUNCTIONS
// ============================================================================

/**
 * @brief Store arbitrary data with a key
 * 
 * @param key Storage key (module-specific)
 * @param data Pointer to data to store
 * @param size Size of data in bytes
 * @param verify If true, verify the data after writing
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_write(storage_key_t key, const void *data, size_t size, bool verify);

/**
 * @brief Read arbitrary data by key
 * 
 * @param key Storage key
 * @param data Pointer to buffer to read into
 * @param size Size of buffer in bytes
 * @param bytes_read Pointer to store actual bytes read (can be NULL)
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_read(storage_key_t key, void *data, size_t size, size_t *bytes_read);

/**
 * @brief Check if a key exists in storage
 * 
 * @param key Storage key to check
 * @return true if key exists, false otherwise
 */
bool storage_exists(storage_key_t key);

/**
 * @brief Delete a key from storage
 * 
 * @param key Storage key to delete
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_delete(storage_key_t key);

/**
 * @brief Get the size of data stored for a key
 * 
 * @param key Storage key
 * @param size Pointer to store the size (can be NULL)
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_get_size(storage_key_t key, size_t *size);

// ============================================================================
// TYPED STORAGE FUNCTIONS (CONVENIENCE WRAPPERS)
// ============================================================================

/**
 * @brief Store a typed structure
 * 
 * @param key Storage key
 * @param data Pointer to structure to store
 * @param verify If true, verify the data after writing
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
#define storage_write_struct(key, data, verify) \
    storage_write(key, (data), sizeof(*(data)), verify)

/**
 * @brief Read a typed structure
 * 
 * @param key Storage key
 * @param data Pointer to structure to read into
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
#define storage_read_struct(key, data) \
    storage_read(key, (data), sizeof(*(data)), NULL)

/**
 * @brief Store a string
 * 
 * @param key Storage key
 * @param str String to store (null-terminated)
 * @param verify If true, verify the data after writing
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_write_string(storage_key_t key, const char *str, bool verify);

/**
 * @brief Read a string
 * 
 * @param key Storage key
 * @param buffer Buffer to read into
 * @param buffer_size Size of buffer
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_read_string(storage_key_t key, char *buffer, size_t buffer_size);

/**
 * @brief Store an integer value
 * 
 * @param key Storage key
 * @param value Integer value to store
 * @param verify If true, verify the data after writing
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_write_int(storage_key_t key, int32_t value, bool verify);

/**
 * @brief Read an integer value
 * 
 * @param key Storage key
 * @param value Pointer to store the integer value
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_read_int(storage_key_t key, int32_t *value);

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Clear all stored data (factory reset)
 * 
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_clear_all(void);

/**
 * @brief Reinitialize storage (recovery from corruption)
 * 
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_reinit(void);

/**
 * @brief Defragment storage (optimize space usage)
 * 
 * @return storage_result_t STORAGE_SUCCESS on success, error code on failure
 */
storage_result_t storage_defragment(void);

/**
 * @brief Get error string for storage result
 * 
 * @param result Storage result code
 * @return const char* Error description string
 */
const char* storage_error_string(storage_result_t result);

// ============================================================================
// MODULE-SPECIFIC KEY DEFINITIONS
// ============================================================================

/**
 * @brief Key ranges for different modules
 * Each module should use its own range to avoid conflicts
 */
#define STORAGE_KEY_BASE_DEVICE_CONFIG    0x1000  /**< Device configuration keys */
#define STORAGE_KEY_BASE_BLE_CONFIG       0x2000  /**< BLE configuration keys */
#define STORAGE_KEY_BASE_RELAY_CONFIG     0x3000  /**< Relay configuration keys */
#define STORAGE_KEY_BASE_SIREN_CONFIG     0x4000  /**< Siren configuration keys */
#define STORAGE_KEY_BASE_ADC_CONFIG       0x5000  /**< ADC configuration keys */
#define STORAGE_KEY_BASE_WATCHDOG_CONFIG  0x6000  /**< Watchdog configuration keys */
#define STORAGE_KEY_BASE_USER_DATA        0x7000  /**< User data keys */
#define STORAGE_KEY_BASE_LOGS             0x8000  /**< Log data keys */
#define STORAGE_KEY_BASE_TEMP             0x9000  /**< Temporary data keys */

// ============================================================================
// LEGACY COMPATIBILITY (DEPRECATED)
// ============================================================================

// Forward declarations for legacy functions
struct device_config_storage;
struct terminal_info;

/**
 * @brief Legacy function - use storage_write_struct() instead
 * @deprecated Use storage_write_struct() with appropriate key
 */
int storage_save_device_config(const struct device_config_storage *config);

/**
 * @brief Legacy function - use storage_read_struct() instead  
 * @deprecated Use storage_read_struct() with appropriate key
 */
int storage_load_device_config(struct device_config_storage *config);

/**
 * @brief Legacy function - use storage_write_struct() instead
 * @deprecated Use storage_write_struct() with appropriate key
 */
int storage_save_terminal_info(const struct terminal_info *info);

/**
 * @brief Legacy function - use storage_read_struct() instead
 * @deprecated Use storage_read_struct() with appropriate key
 */
int storage_load_terminal_info(struct terminal_info *info);

#ifdef __cplusplus
}
#endif