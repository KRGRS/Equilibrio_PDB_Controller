#include "sx127x_reg.h"
#include <string.h>
#include "debug_log.h"

static inline int _hw_transfer(sx127x_hal_t *hw, const uint8_t *tx, uint8_t *rx, size_t len) {
  return sx127x_hal_transfer(hw, tx, rx, len) == 0 ? 0 : -1;
}

sx127x_status_t sx127x_reg_read(sx127x_hal_t *hw, uint8_t addr, uint8_t *out) {
  if (!hw || !out) return SX127X_ERR_ARG;

  size_t len = 2;
  uint8_t tx[len];
  uint8_t rx[len];
  tx[0] = addr & SPI_READ_MASK;
  tx[1] = 0x00;

  if (_hw_transfer(hw, tx, rx, len) != 0) {
    LOG_ERROR("sx127x_reg_read: SPI read 0x%02X failed", addr);
    return SX127X_ERR_SPI;
  }
  *out = rx[1];
  LOG_DEBUG("sx127x_reg_read: 0x%02X = 0x%02X", addr, *out);
  return SX127X_OK;
}

sx127x_status_t sx127x_reg_write(sx127x_hal_t *hw, uint8_t addr, uint8_t val) {
  if (!hw) return SX127X_ERR_ARG;
  uint8_t tx[2];
  uint8_t rx[2];
  tx[0] = addr | SPI_WRITE_MASK;
  tx[1] = val;
  if (_hw_transfer(hw, tx, rx, 2) != 0) {
    LOG_ERROR("sx127x_reg_write: SPI write 0x%02X failed", addr);
    return SX127X_ERR_SPI;
  }
  LOG_DEBUG("sx127x_reg_write: 0x%02X <- 0x%02X", addr, val);
  return SX127X_OK;
}

sx127x_status_t sx127x_reg_read_burst(sx127x_hal_t *hw, uint8_t addr, uint8_t *buf, size_t len) {
  if (!hw || (!buf && len)) return SX127X_ERR_ARG;
  if (len == 0) return SX127X_OK;

  size_t total = len + 1;
  uint8_t tx[total];
  uint8_t rx[total];
  tx[0] = addr & SPI_READ_MASK;
  for (size_t i = 1; i < total; ++i) tx[i] = 0x00;

  if (_hw_transfer(hw, tx, rx, total) != 0) {
    LOG_ERROR("sx127x_reg_read_burst: SPI read 0x%02X len=%u failed", addr, (unsigned)len);
    return SX127X_ERR_SPI;
  }

  for (size_t i = 0; i < len; ++i) buf[i] = rx[i + 1];
  LOG_DEBUG("sx127x_reg_read_burst: 0x%02X len=%u", addr, (unsigned)len);
  return SX127X_OK;
}

sx127x_status_t sx127x_reg_write_burst(sx127x_hal_t *hw, uint8_t addr, const uint8_t *buf, size_t len) {
  if (!hw || (!buf && len)) return SX127X_ERR_ARG;
  if (len == 0) return SX127X_OK;

  size_t total = len + 1;
  uint8_t tx[total];
  uint8_t rx[total];
  tx[0] = addr | SPI_WRITE_MASK;
  for (size_t i = 0; i < len; ++i) tx[i + 1] = buf[i];

  if (_hw_transfer(hw, tx, rx, total) != 0) {
    LOG_ERROR("sx127x_reg_write_burst: SPI write 0x%02X len=%u failed", addr, (unsigned)len);
    return SX127X_ERR_SPI;
  }
  LOG_DEBUG("sx127x_reg_write_burst: 0x%02X len=%u", addr, (unsigned)len);
  return SX127X_OK;
}

sx127x_status_t sx127x_reg_update_bits(sx127x_hal_t *hw, uint8_t addr, uint8_t mask, uint8_t value) {
  if (!hw) return SX127X_ERR_ARG;
  uint8_t v;
  sx127x_status_t st = sx127x_reg_read(hw, addr, &v);
  if (st != SX127X_OK) return st;
  v = (v & ~mask) | (value & mask);
  LOG_DEBUG("sx127x_reg_update_bits: 0x%02X mask=0x%02X value=0x%02X -> 0x%02X", addr, mask, value, v);
  return sx127x_reg_write(hw, addr, v);
}
