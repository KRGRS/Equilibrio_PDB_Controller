#ifndef SX127X_HAL_H
#define SX127X_HAL_H

#include "stm32l4xx_hal.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct sx127x_hal_s {
  SPI_HandleTypeDef *hspi;
  GPIO_TypeDef *nss_port;
  uint16_t nss_pin;
  GPIO_TypeDef *rst_port;
  uint16_t rst_pin;
  GPIO_TypeDef *irq_port;
  uint16_t irq_pin;
  void (*delay_ms)(uint32_t ms); /* optional override, default osDelay */
  uint32_t (*get_tick_ms)(void); /* optional override, default osKernelGetTickCount */
  void (*log)(const char *fmt, ...); /* optional logging hook */
} sx127x_hal_t;

/* Hardware helpers - very small, board-specific glue */
void sx127x_hal_init(sx127x_hal_t *hw);
void sx127x_hal_reset(sx127x_hal_t *hw);
void sx127x_hal_assert_cs(sx127x_hal_t *hw);
void sx127x_hal_deassert_cs(sx127x_hal_t *hw);
int  sx127x_hal_transfer(sx127x_hal_t *hw, const uint8_t *tx, uint8_t *rx, size_t len);
void sx127x_hal_delay_ms(sx127x_hal_t *hw, uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif /* SX127X_HAL_H */
