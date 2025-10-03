#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

uint8_t *handle_mode0(int value, uint8_t *rsp_len);
uint8_t *handle_mode1(int value, uint8_t *rsp_len);
uint8_t *handle_mode2(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif