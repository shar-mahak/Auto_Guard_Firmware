#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CMD_LEN 50

uint8_t *process_cmd(const char *cmd_str, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif