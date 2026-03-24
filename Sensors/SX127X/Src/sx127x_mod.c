#include "sx127x_mod.h"
#include "sx127x_radio.h"
#include <string.h>
#include "debug_log.h"

sx127x_status_t sx127x_dev_validate(const sx127x_dev_t *dev) {
  if (!dev) return SX127X_ERR_ARG;
  if (!dev->hw.hspi) return SX127X_ERR_ARG;
  if (dev->modem.spreading_factor < 6 || dev->modem.spreading_factor > 12) return SX127X_ERR_ARG;
  if (dev->modem.symb_timeout == 0) return SX127X_ERR_ARG;
  return SX127X_OK;
}

sx127x_status_t sx127x_dev_init(sx127x_dev_t *dev) {

  if (!dev) return SX127X_ERR_ARG;

  sx127x_status_t st = sx127x_dev_validate(dev);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_init(&dev->hw);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_set_frequency(&dev->hw, dev->packet.freq_hz);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_set_pa(&dev->hw, &dev->pa);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_set_ocp(&dev->hw, &dev->ocp);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_set_lna(&dev->hw, &dev->lna);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_config_modem(&dev->hw, &dev->modem);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_config_packet(&dev->hw, &dev->packet);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_set_fifo_base(&dev->hw, 0x00, 0x00);
  if (st != SX127X_OK) return st;

    uint8_t mc2 = 0, st_lsb = 0;
    sx127x_reg_read(&dev->hw, REG_MODEM_CONFIG_2, &mc2);
    sx127x_reg_read(&dev->hw, REG_SYMB_TIMEOUT_LSB, &st_lsb);

    uint16_t symb_timeout = ((uint16_t)(mc2 & 0x03) << 8) | st_lsb;

    LOG_INFO("MC2=0x%02X SYMB_TIMEOUT_LSB=0x%02X -> symb_timeout=%u",
            mc2, st_lsb, symb_timeout);

  return sx127x_radio_set_mode(&dev->hw, SX127X_MODE_STDBY);
}

sx127x_status_t sx127x_dev_transmit(sx127x_dev_t *dev, const uint8_t *buf, size_t len) {
  if (!dev || (!buf && len)) return SX127X_ERR_ARG;

  sx127x_status_t st = sx127x_radio_begin_packet(&dev->hw);
  if (st != SX127X_OK) return st;

  st = sx127x_radio_write_fifo(&dev->hw, buf, len);
  if (st != SX127X_OK) return st;

  return sx127x_radio_end_packet(&dev->hw, dev->async_tx);
}

sx127x_status_t sx127x_dev_receive_once(sx127x_dev_t *dev, uint32_t timeout_ms, uint8_t *buf, uint8_t *len) {
  if (!dev || !buf || !len) return SX127X_ERR_ARG;

  sx127x_status_t st = sx127x_radio_prepare_rx(&dev->hw, SX127X_MODE_RXSINGLE);
  if (st != SX127X_OK) return st;

  return sx127x_radio_receive_single(&dev->hw, timeout_ms, buf, len);
}

sx127x_status_t sx127x_dev_receive_continuous(sx127x_dev_t *dev,
                                              uint32_t timeout_ms,
                                              uint8_t *buf,
                                              uint8_t *len){
  if (!dev || !buf || !len) return SX127X_ERR_ARG;
  return sx127x_radio_receive_continuous(&dev->hw, timeout_ms, buf, len);
}; 



void sx127x_dev_set_irq_callback(sx127x_dev_t *dev, void (*cb)(sx127x_dev_t *dev, uint8_t irq_flags, void *arg), void *arg) {
  if (!dev) return;

  //dev->irq_cb = cb;
  dev->irq_cb_arg = arg;
}

sx127x_status_t sx127x_dev_handle_dio_interrupt(sx127x_dev_t *dev) {
  if (!dev) return SX127X_ERR_ARG;
  uint8_t irq_flags = 0;
  sx127x_status_t st = sx127x_reg_read(&dev->hw, REG_IRQ_FLAGS, &irq_flags);
  if (st != SX127X_OK) return st;

  /* Clear the IRQ flags that are set by writing 1s */
  sx127x_reg_write(&dev->hw, REG_IRQ_FLAGS, irq_flags);

  /* Invoke user callback if present */
  //if (dev->irq_cb) dev->irq_cb(dev, irq_flags, dev->irq_cb_arg);

  return SX127X_OK;
}
