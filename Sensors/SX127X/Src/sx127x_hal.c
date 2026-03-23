#include "sx127x_hal.h"
#include "stm32l4xx_hal.h"
#include "cmsis_os2.h"
#include <string.h>
#include "debug_log.h"

static void _os_delay_ms(uint32_t ms) { osDelay(ms); }
static uint32_t _os_get_tick(void) { return osKernelGetTickCount(); }

void sx127x_hal_init(sx127x_hal_t *hw) {
  if (!hw) return;
  LOG_DEBUG("sx127x_hal_init");
  if (!hw->delay_ms) hw->delay_ms = _os_delay_ms;
  if (!hw->get_tick_ms) hw->get_tick_ms = _os_get_tick;
}

void sx127x_hal_reset(sx127x_hal_t *hw) {
  if (!hw) return;
  HAL_GPIO_WritePin(hw->rst_port, hw->rst_pin, GPIO_PIN_RESET);
  sx127x_hal_delay_ms(hw, 50);
  HAL_GPIO_WritePin(hw->rst_port, hw->rst_pin, GPIO_PIN_SET);
  sx127x_hal_delay_ms(hw, 50);
}

void sx127x_hal_assert_cs(sx127x_hal_t *hw) {
  if (!hw) return;
  HAL_GPIO_WritePin(hw->nss_port, hw->nss_pin, GPIO_PIN_RESET);
}

void sx127x_hal_deassert_cs(sx127x_hal_t *hw) {
  if (!hw) return;
  HAL_GPIO_WritePin(hw->nss_port, hw->nss_pin, GPIO_PIN_SET);
}

int sx127x_hal_transfer(sx127x_hal_t *hw, const uint8_t *tx, uint8_t *rx, size_t len) {
  if (!hw || !hw->hspi || (!tx && !rx) || len == 0) return -1;
  sx127x_hal_assert_cs(hw);
  HAL_StatusTypeDef st = HAL_SPI_TransmitReceive(hw->hspi, (uint8_t*)tx, rx, (uint16_t)len, HAL_MAX_DELAY);
  sx127x_hal_deassert_cs(hw);

  if (st != HAL_OK) {
    LOG_ERROR("sx127x_hal_transfer: SPI transfer failed");
    return -2;
  }
  return 0;
}

void sx127x_hal_delay_ms(sx127x_hal_t *hw, uint32_t ms) {
  if (hw && hw->delay_ms) hw->delay_ms(ms);
}
