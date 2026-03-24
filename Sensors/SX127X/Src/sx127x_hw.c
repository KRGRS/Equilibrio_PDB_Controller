#include "sx127x_hw.h"
#include "stm32l4xx_hal.h"
#include "cmsis_os2.h"
#include <string.h>
#include "debug_log.h"
#include "stm32l4xx_hal_def.h"
#include "stm32l4xx_hal_spi.h"

extern osMutexId_t g_spi_mutex;

static void _os_delay_ms(uint32_t ms) { 
  osDelay(ms); 
}; 

static uint32_t _os_get_tick_ms(void) {
  uint32_t ticks = osKernelGetTickCount();
  uint32_t freq  = osKernelGetTickFreq();
  return (ticks * 1000U) / freq;
}

sx127x_status_t sx127x_hw_init(sx127x_hw_t *hw) {
  
  if (!hw) return SX127X_ERR_ARG;
  LOG_DEBUG("sx127x_hal_init");

  // set overrides if specified
  if (!hw->delay_ms) hw->delay_ms = _os_delay_ms;
  if (!hw->get_tick_ms) hw->get_tick_ms = _os_get_tick_ms;

  return SX127X_OK; 
}

sx127x_status_t sx127x_hw_reset(sx127x_hw_t *hw) {

  if (!hw) return SX127X_ERR_ARG;
  HAL_GPIO_WritePin(hw->rst_port, hw->rst_pin, GPIO_PIN_RESET);
  sx127x_hw_delay_ms(hw, SX127X_SPI_DELAY_MS);
  HAL_GPIO_WritePin(hw->rst_port, hw->rst_pin, GPIO_PIN_SET);
  sx127x_hw_delay_ms(hw, SX127X_SPI_DELAY_MS);
  return SX127X_OK; 
}

sx127x_status_t sx127x_hw_assert_cs(sx127x_hw_t *hw) {
  if (!hw) return SX127X_ERR_ARG;
  HAL_GPIO_WritePin(hw->nss_port, hw->nss_pin, GPIO_PIN_RESET);
  return SX127X_OK; 
}

sx127x_status_t sx127x_hw_deassert_cs(sx127x_hw_t *hw) {
  if (!hw) return SX127X_ERR_ARG;
  HAL_GPIO_WritePin(hw->nss_port, hw->nss_pin, GPIO_PIN_SET);
  return SX127X_OK; 
}

void sx127x_hw_delay_ms(sx127x_hw_t *hw, uint32_t ms) {
  if (hw && hw->delay_ms) hw->delay_ms(ms);
}

sx127x_status_t sx127x_spi_transfer(sx127x_hw_t *hw, const uint8_t *tx, uint8_t *rx, size_t len){
  if(!hw || !hw->hspi || (!tx && !rx) || len == 0) return SX127X_ERR_ARG; 

  if (g_spi_mutex) osMutexAcquire(g_spi_mutex, osWaitForever);

  sx127x_hw_assert_cs(hw); 

  HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(hw->hspi, (uint8_t*) tx, rx, (uint16_t) len, HAL_MAX_DELAY); 

  sx127x_hw_deassert_cs(hw);
  
  if (g_spi_mutex) osMutexRelease(g_spi_mutex);

  if(st != HAL_OK){
    LOG_ERROR("sx127x_hal_transfer: SPI transfer failed"); 
    return SX127X_ERR_SPI; 
  }

  return SX127X_OK; 
}

sx127x_status_t sx127x_reg_read(sx127x_hw_t *hw, uint8_t addr, uint8_t *out) {
  if (!hw || !out) return SX127X_ERR_ARG;

  size_t len = 2;
  uint8_t tx[len];
  uint8_t rx[len];
  tx[0] = addr & SPI_READ_MASK;
  tx[1] = 0x00;

  if (sx127x_spi_transfer(hw, tx, rx, len) != SX127X_OK) {
    LOG_ERROR("sx127x_reg_read: SPI read 0x%02X failed", addr);
    return SX127X_ERR_SPI;
  }

  *out = rx[1];
  //LOG_DEBUG("sx127x_reg_read: 0x%02X = 0x%02X", addr, *out);
  return SX127X_OK;
}

sx127x_status_t sx127x_reg_write(sx127x_hw_t *hw, uint8_t addr, uint8_t val) {
  if (!hw) return SX127X_ERR_ARG;

  size_t len = 2; 
  uint8_t tx[len];
  uint8_t rx[len];
  tx[0] = addr | SPI_WRITE_MASK;
  tx[1] = val;

  if (sx127x_spi_transfer(hw, tx, rx, len) != SX127X_OK) {
    LOG_ERROR("sx127x_reg_write: SPI write 0x%02X failed", addr);
    return SX127X_ERR_SPI;
  }

  //LOG_DEBUG("sx127x_reg_write: 0x%02X <- 0x%02X", addr, val);
  return SX127X_OK;
}

sx127x_status_t sx127x_reg_read_burst(sx127x_hw_t *hw, uint8_t addr, uint8_t *buf, size_t len) {
  if (!hw || (!buf && len)) return SX127X_ERR_ARG;
  if (len == 0) return SX127X_OK;

  size_t total = len + 1;
  uint8_t tx[total];
  uint8_t rx[total];

  tx[0] = addr & SPI_READ_MASK;
  for (size_t i = 1; i < total; ++i) tx[i] = 0x00;

  if (sx127x_spi_transfer(hw, tx, rx, total) != SX127X_OK) {
    LOG_ERROR("sx127x_reg_read_burst: SPI read 0x%02X len=%u failed", addr, (unsigned)len);
    return SX127X_ERR_SPI;
  }

  for (size_t i = 0; i < len; ++i) {
    buf[i] = rx[i + 1];
  }

  return SX127X_OK;
}

sx127x_status_t sx127x_reg_write_burst(sx127x_hw_t *hw, uint8_t addr, const uint8_t *buf, size_t len) {
  if (!hw || (!buf && len)) return SX127X_ERR_ARG;
  if (len == 0) return SX127X_OK;

  size_t total = len + 1;
  uint8_t tx[total];
  uint8_t rx[total];

  tx[0] = addr | SPI_WRITE_MASK;
  for (size_t i = 0; i < len; ++i) {
    tx[i + 1] = buf[i];
  }

  if (sx127x_spi_transfer(hw, tx, rx, total) != SX127X_OK) {
    LOG_ERROR("sx127x_reg_write_burst: SPI write 0x%02X len=%u failed", addr, (unsigned)len);
    return SX127X_ERR_SPI;
  }

  return SX127X_OK;
}

sx127x_status_t sx127x_reg_update_bits(sx127x_hw_t *hw, uint8_t addr, uint8_t mask, uint8_t value) {
  if (!hw) return SX127X_ERR_ARG;
  uint8_t v;
  sx127x_status_t st = sx127x_reg_read(hw, addr, &v);
  if (st != SX127X_OK) return st;
  v = (v & ~mask) | (value & mask);
  //LOG_DEBUG("sx127x_reg_update_bits: 0x%02X mask=0x%02X value=0x%02X -> 0x%02X", addr, mask, value, v);
  return sx127x_reg_write(hw, addr, v);
}
