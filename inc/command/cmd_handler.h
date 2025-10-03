#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CMD_LEN 32  // Reduced for RAM optimization


uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len);

uint8_t *process_cmd_with_imei(const char *cmd_str, const uint8_t *imei_data, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif