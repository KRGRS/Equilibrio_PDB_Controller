/**
 * @file sx127x_hal.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-23
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef SX127X_HAL_H
#define SX127X_HAL_H

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Registers (subset, add more if needed)
#define REG_FIFO 0x00
#define REG_OP_MODE 0x01
#define REG_FR_MSB 0x06
#define REG_FR_MID 0x07
#define REG_FR_LSB 0x08
#define REG_PA_CONFIG 0x09
#define REG_OCP 0x0B
#define REG_LNA 0x0C
#define REG_FIFO_ADDR_PTR 0x0D
#define REG_FIFO_TX_BASE_ADDR 0x0E
#define REG_FIFO_RX_BASE_ADDR 0x0F
#define REG_FIFO_RX_CURRENT_ADDR 0x10
#define REG_IRQ_FLAGS 0x12
#define REG_RX_NB_BYTES 0x13
#define REG_MODEM_STAT 0x18
#define REG_PKT_SNR_VALUE 0x19
#define REG_PKT_RSSI_VALUE 0x1A
#define REG_RSSI_VALUE 0x1B
#define REG_MODEM_CONFIG_1 0x1D
#define REG_MODEM_CONFIG_2 0x1E
#define REG_SYMB_TIMEOUT_LSB 0x1F
#define REG_PREAMBLE_MSB 0x20
#define REG_PREAMBLE_LSB 0x21
#define REG_PAYLOAD_LENGTH 0x22
#define REG_MAX_PAYLOAD_LENGTH 0x23
#define REG_MODEM_CONFIG_3 0x26
#define REG_DETECTION_OPTIMIZE 0x31
#define REG_INVERTIQ 0x33
#define REG_INVERTIQ2 0x3B
#define REG_DETECTION_THRESHOLD 0x37
#define REG_SYNC_WORD 0x39
#define REG_DIO_MAPPING_1 0x40
#define REG_VERSION 0x42
#define REG_PA_DAC 0x4D

// SPI masks
#define SPI_READ_MASK 0x7F
#define SPI_WRITE_MASK 0x80


// delays 
#define SX127X_SPI_DELAY_MS 50

// Status codes for driver layers
typedef enum {
  SX127X_OK = 0,
  SX127X_ERR_ARG,
  SX127X_ERR_SPI,
  SX127X_ERR_TIMEOUT,
  SX127X_ERR_UNSUPPORTED,
  SX127X_ERR_HW,
  SX127X_ERR_VERSION,
} sx127x_status_t;

typedef struct sx127x_hal_s {
  SPI_HandleTypeDef *hspi;
  GPIO_TypeDef *nss_port;
  uint16_t nss_pin;
  GPIO_TypeDef *rst_port;
  uint16_t rst_pin;
  GPIO_TypeDef *irq_port;
  uint16_t irq_pin;
  void (*delay_ms)(uint32_t ms); // optional override, default osDelay
  uint32_t (*get_tick_ms)(void); // optional override, default osKernelGetTickCount

} sx127x_hw_t;

/**
 * @brief 
 * 
 * @param hw 
 */
sx127x_status_t sx127x_hw_init(sx127x_hw_t *hw);

/**
 * @brief 
 * 
 * @param hw 
 */
sx127x_status_t sx127x_hw_reset(sx127x_hw_t *hw);

/**
 * @brief 
 * 
 * @param hw 
 */
sx127x_status_t sx127x_hw_assert_cs(sx127x_hw_t *hw);

/**
 * @brief 
 * 
 * @param hw 
 */
sx127x_status_t sx127x_hw_deassert_cs(sx127x_hw_t *hw);

/**
 * @brief 
 * 
 * @param hw 
 * @param ms 
 */
void sx127x_hw_delay_ms(sx127x_hw_t *hw, uint32_t ms);

/**
 * @brief 
 * 
 * @param hw 
 * @param tx 
 * @param rx 
 * @param len 
 * @return sx127x_status_t 
 */
sx127x_status_t sx127x_spi_transfer(sx127x_hw_t *hw, const uint8_t *tx, uint8_t *rx, size_t len); 

/**
 * @brief 
 * 
 * @param hw 
 * @param addr 
 * @param out 
 * @return sx127x_status_t 
 */
sx127x_status_t sx127x_reg_read(sx127x_hw_t *hw, uint8_t addr, uint8_t *out);

/**
 * @brief 
 * 
 * @param hw 
 * @param addr 
 * @param val 
 * @return sx127x_status_t 
 */
sx127x_status_t sx127x_reg_write(sx127x_hw_t *hw, uint8_t addr, uint8_t val);

/**
 * @brief 
 * 
 * @param hw 
 * @param addr 
 * @param buf 
 * @param len 
 * @return sx127x_status_t 
 */
sx127x_status_t sx127x_reg_read_burst(sx127x_hw_t *hw, uint8_t addr, uint8_t *buf, size_t len);

/**
 * @brief 
 * 
 * @param hw 
 * @param addr 
 * @param buf 
 * @param len 
 * @return sx127x_status_t 
 */
sx127x_status_t sx127x_reg_write_burst(sx127x_hw_t *hw, uint8_t addr, const uint8_t *buf, size_t len);

/**
 * @brief 
 * 
 * @param hw 
 * @param addr 
 * @param mask 
 * @param value 
 * @return sx127x_status_t 
 */
sx127x_status_t sx127x_reg_update_bits(sx127x_hw_t *hw, uint8_t addr, uint8_t mask, uint8_t value);

#endif /* SX127X_HAL_H */
