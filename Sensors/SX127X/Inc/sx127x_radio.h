/**
 * @file sx127x_radio.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-23
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef SX127X_RADIO_H
#define SX127X_RADIO_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "sx127x_hw.h"

/* Mode enum mirrors register encodings [0..7] */
typedef enum {
  SX127X_MODE_SLEEP = 0,
  SX127X_MODE_STDBY = 1,
  SX127X_MODE_FSTX = 2,
  SX127X_MODE_TX = 3,
  SX127X_MODE_FSRX = 4,
  SX127X_MODE_RXCONT = 5,
  SX127X_MODE_RXSINGLE = 6,
  SX127X_MODE_CAD = 7
} sx127x_mode_t;

/* Semantic modem parameters */
typedef enum {
  BW_7_8KHZ = 0,
  BW_10_4KHZ,
  BW_15_6KHZ,
  BW_20_8KHZ,
  BW_31_25KHZ,
  BW_41_7KHZ,
  BW_62_5KHZ,
  BW_125KHZ,
  BW_250KHZ,
  BW_500KHZ
} sx127x_bandwidth_t;

typedef enum {
  CR_4_5 = 1,
  CR_4_6 = 2,
  CR_4_7 = 3,
  CR_4_8 = 4
} sx127x_codingrate_t;

/* modem config (LoRa) */
typedef struct {
  sx127x_bandwidth_t bandwidth;
  sx127x_codingrate_t coding_rate;
  uint8_t implicit_hdr; /* 0 explicit, 1 implicit */
  uint8_t spreading_factor; /* 6..12 */
  uint8_t crc_on; /* 0/1 */
  uint16_t symb_timeout;
  uint8_t low_datarate_optimize; /* 0/1 */
  uint8_t agc_auto_on; /* 0/1 */
} sx127x_lora_modem_t;

typedef struct {
  uint32_t freq_hz;
  uint8_t sync_word;
  uint16_t preamble_len;
  uint8_t payload_len; /* used for implicit */
  bool invert_iq;
} sx127x_packet_cfg_t;

typedef struct {
  uint8_t pa_select; /* 0/1 */
  uint8_t max_power; /* 0..7 */
  uint8_t output_power; /* 0..15 */
} sx127x_pa_cfg_t;

typedef struct {
  uint8_t ocp_on;
  uint8_t ocp_trim;
} sx127x_ocp_t;

typedef struct {
  uint8_t lna_gain;
  uint8_t lna_boost_lf;
  uint8_t lna_boost_hf;
} sx127x_lna_t;

/* High-level radio operations - semantic */
sx127x_status_t sx127x_radio_init(sx127x_hw_t *hw);
sx127x_status_t sx127x_radio_whoami(sx127x_hw_t *hw);
sx127x_status_t sx127x_radio_set_mode(sx127x_hw_t *hw, sx127x_mode_t mode);
sx127x_status_t sx127x_radio_set_frequency(sx127x_hw_t *hw, uint32_t freq_hz);
sx127x_status_t sx127x_radio_set_pa(sx127x_hw_t *hw, const sx127x_pa_cfg_t *pa);
sx127x_status_t sx127x_radio_set_ocp(sx127x_hw_t *hw, const sx127x_ocp_t *ocp);
sx127x_status_t sx127x_radio_set_lna(sx127x_hw_t *hw, const sx127x_lna_t *lna);
sx127x_status_t sx127x_radio_config_modem(sx127x_hw_t *hw, const sx127x_lora_modem_t *m);
sx127x_status_t sx127x_radio_config_packet(sx127x_hw_t *hw, const sx127x_packet_cfg_t *p);

/* FIFO and transmit/receive helpers */
sx127x_status_t sx127x_radio_set_fifo_base(sx127x_hw_t *hw, uint8_t tx_base, uint8_t rx_base);
sx127x_status_t sx127x_radio_begin_packet(sx127x_hw_t *hw);
sx127x_status_t sx127x_radio_write_fifo(sx127x_hw_t *hw, const uint8_t *data, size_t len);
sx127x_status_t sx127x_radio_end_packet(sx127x_hw_t *hw, bool async);

sx127x_status_t sx127x_radio_prepare_rx(sx127x_hw_t *hw, sx127x_mode_t rx_mode);
sx127x_status_t sx127x_radio_receive_single(sx127x_hw_t *hw, uint32_t timeout_ms, uint8_t *out, uint8_t *out_len);

/* Utility */
bool sx127x_radio_is_transmitting(sx127x_hw_t *hw);
sx127x_status_t sx127x_dumpRegisters(sx127x_hw_t *dev); 

sx127x_status_t sx127x_radio_receive_continuous(sx127x_hw_t *hw,
                                                uint32_t timeout_ms,
                                                uint8_t *out,
                                                uint8_t *out_len); 

#endif /* SX127X_RADIO_H */
