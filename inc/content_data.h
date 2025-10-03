#pragma once
#include <stdint.h>

// Content data structures and function prototypes

#define CONTENT_R_LEN 12  // same as your esp32 content length

extern const uint8_t content_r_ign_on[CONTENT_R_LEN];
extern const uint8_t content_r_ign_off[CONTENT_R_LEN];
extern const uint8_t content_r_srn_off[CONTENT_R_LEN];
extern const uint8_t content_r_srn_on[CONTENT_R_LEN];
extern const uint8_t content_r_protect_on[CONTENT_R_LEN];
extern const uint8_t content_r_protect_off[CONTENT_R_LEN];
extern const uint8_t content_r_main_on[CONTENT_R_LEN];
extern const uint8_t content_r_main_off[CONTENT_R_LEN];
extern const uint8_t content_r_snz_on[CONTENT_R_LEN];
extern const uint8_t content_r_snz_off[CONTENT_R_LEN];
extern const uint8_t content_r_cna_main_on[CONTENT_R_LEN];
extern const uint8_t content_r_charge_on[CONTENT_R_LEN];
extern const uint8_t content_r_charge_off[CONTENT_R_LEN];
extern const uint8_t content_r_cna_charge_off[CONTENT_R_LEN];
extern const uint8_t content_r_cna_relay_on[CONTENT_R_LEN];
extern const uint8_t content_r_relay_on_so[CONTENT_R_LEN];
extern const uint8_t content_r_CNA_power[CONTENT_R_LEN];
extern const uint8_t content_r_imei_ok[CONTENT_R_LEN];
extern const uint8_t content_r_imei_error[CONTENT_R_LEN];
extern const uint8_t content_r_INFOLOG[4];
extern const uint8_t content_r_MODE_0_ON[CONTENT_R_LEN];
extern const uint8_t content_r_MODE_1_ON[CONTENT_R_LEN];
extern const uint8_t content_r_MODE_2_ON[CONTENT_R_LEN];