/*
 * open_ecu.h — Clean-room Saab 9-3 (9440) C99 protocol reference header (openECU)
 * Mapped out at 3 AM so these cars stay on the road. Every donation helps! 😂
 * Tip jar: https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD
 * SPDX-License-Identifier: MIT
 */

#ifndef OPEN_ECU_H
#define OPEN_ECU_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define T8_PBUS_DIAG_RX_ID        0x7E0u
#define T8_PBUS_DIAG_TX_ID        0x7E8u
#define T8_PBUS_UUDT_TX_ID        0x5E8u
#define T8_PBUS_RPM_ID            0x110u
#define T8_PBUS_TORQUE_ID         0x120u
#define T8_PBUS_TELEM_300_ID      0x300u
#define T8_PBUS_BOOST_301_ID      0x301u
#define T8_PBUS_COOLANT_510_ID    0x510u

#define T8_SEC_ALGO_ID            0x0339u
#define T8_SPS_CHUNK_BYTES        234u
#define T8_CPID_POST_FLASH_RESET  0x16u

/* Piecewise B207R 0x301 Byte 1 boost/vacuum decoder returning 0.1 PSI units */
static inline int16_t t8_decode_boost_301_psi_x10(uint8_t b1) {
    if (b1 <= 48u) {
        return (int16_t)(-29 + ((int32_t)b1 * 29 + 24) / 48);
    } else if (b1 <= 199u) {
        return (int16_t)(((int32_t)(b1 - 48u) * 145 + 75) / 151);
    }
    return (int16_t)(145 + (((int32_t)(b1 - 199u) * 58 + 28) / 56));
}

static inline int16_t t8_decode_obd0e_ign_deg_x10(uint8_t raw_d3) {
    return (int16_t)((int16_t)raw_d3 * 5 - 640);
}

static inline void t8_build_sram_rmba23(uint8_t can_sf[8], uint32_t sram_addr24, uint8_t len_1_to_12) {
    if (len_1_to_12 > 12u) len_1_to_12 = 12u;
    can_sf[0] = 0x06u;
    can_sf[1] = 0x23u;
    can_sf[2] = (uint8_t)((sram_addr24 >> 16) & 0xFFu);
    can_sf[3] = (uint8_t)((sram_addr24 >> 8) & 0xFFu);
    can_sf[4] = (uint8_t)(sram_addr24 & 0xFFu);
    can_sf[5] = 0x00u;
    can_sf[6] = len_1_to_12;
    can_sf[7] = 0x00u;
}

static inline void t8_build_post_flash_reset_ae16(uint8_t can_sf[8]) {
    memset(can_sf, 0, 8u);
    can_sf[0] = 0x02u;
    can_sf[1] = 0xAEu;
    can_sf[2] = T8_CPID_POST_FLASH_RESET;
}

#ifdef __cplusplus
}
#endif

#endif /* OPEN_ECU_H */
