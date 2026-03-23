#ifndef SX127X_MOD_H
#define SX127X_MOD_H

#include "sx127x_radio.h"
#include "sx127x_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* High-level device instance used by application code */
typedef struct {
  sx127x_hal_t hw;
  sx127x_lora_modem_t modem;
  sx127x_packet_cfg_t packet;
  sx127x_pa_cfg_t pa;
  sx127x_ocp_t ocp;
  sx127x_lna_t lna;
  bool async_tx;
  /* IRQ callback: called when DIO interrupt occurs; irq_flags contains REG_IRQ_FLAGS */
  void (*irq_cb)(sx127x_dev_t *dev, uint8_t irq_flags, void *arg);
  void *irq_cb_arg;
} sx127x_dev_t;

/* Initialize device instance: validates config and programs registers */
sx127x_status_t sx127x_dev_init(sx127x_dev_t *dev);

/* Transmit a buffer (blocking or async depending on dev->async_tx) */
sx127x_status_t sx127x_dev_transmit(sx127x_dev_t *dev, const uint8_t *buf, size_t len);

/* Receive one packet into buffer (blocking) */
sx127x_status_t sx127x_dev_receive_once(sx127x_dev_t *dev, uint32_t timeout_ms, uint8_t *buf, uint8_t *len);

/* Validate configuration helper */
sx127x_status_t sx127x_dev_validate(const sx127x_dev_t *dev);

/* IRQ wiring: call from your EXTI/DIO handler to notify the driver of a DIO event */
void sx127x_dev_set_irq_callback(sx127x_dev_t *dev, void (*cb)(sx127x_dev_t *dev, uint8_t irq_flags, void *arg), void *arg);
sx127x_status_t sx127x_dev_handle_dio_interrupt(sx127x_dev_t *dev);

#ifdef __cplusplus
}
#endif

#endif /* SX127X_MOD_H */
