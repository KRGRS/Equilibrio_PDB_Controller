#include "lora_radio.h"
#include "cmsis_os2.h"
#include "debug_log.h"
#include "sx127x.h"

sx127x_status_codes_t sx127x_init(const lora_module_t *dev) {

  if(dev == NULL || dev->hw == NULL || dev->cfg == NULL){
    LOG_ERROR("Paramteres are NULL in Lora-Module initalization!"); 
    return LORA_ERROR; 
  }

  // 1) Reset the device
  sx127x_reset(dev->hw);

  // 2) Check version
  uint8_t version;
  if (sx127x_readRegister(dev->hw, REG_VERSION, &version) != LORA_OK)
    return LORA_ERROR;

  if (version != 0x12){
    LOG_ERROR("SX127x: invalid chip version 0x%02X (expected 0x12)", version);
    return LORA_ERROR;
  }

  // 1) Force FSK sleep (0x00)
  if (sx127x_writeRegister(dev->hw, REG_OP_MODE, NULL_REG) != LORA_OK)
    return LORA_ERROR;
  osDelay(10);

  // 2) Switch to Lora Sleep
  if (sx127x_writeRegister(dev->hw, REG_OP_MODE, LONG_RANGE_MODE_LORA_MODE) != LORA_OK)
    return LORA_ERROR;
  osDelay(10);

  // 3) Set frequency
  if (sx127x_setFrequency(dev->hw, dev->cfg->frequency) != LORA_OK)
    return LORA_ERROR;

  // 4) PA config
  if (sx127x_setPAConfig_reg(dev->hw, &dev->cfg->regPaConfig) != LORA_OK)
    return LORA_ERROR;

  // 5) OCP
  if (sx127x_setOCP(dev->hw, dev->cfg->ocpOn, dev->cfg->ocpTrim) != LORA_OK)
    return LORA_ERROR;

  // 6) LNA
  if (sx127x_setLNA(dev->hw, &dev->cfg->regLna) != LORA_OK)
    return LORA_ERROR;

  // 7) Modem configs
  if (sx127x_setRegModemConfig1(dev->hw, &dev->cfg->regModemConfig1) != LORA_OK)
    return LORA_ERROR;

  if (sx127x_setRegModemConfig2(dev->hw, &dev->cfg->regModemConfig2) != LORA_OK)
    return LORA_ERROR;

  if (sx127x_setRegModemConfig3(dev->hw, &dev->cfg->regModemConfig3) != LORA_OK)
    return LORA_ERROR;

  // 8) LoRa sync word
  if (sx127x_writeRegister(dev->hw, REG_SYNC_WORD, dev->cfg->syncWord) != LORA_OK)
    return LORA_ERROR;

  // 9) Set FIFO base addresses
  if (sx127x_writeRegister(dev->hw, REG_FIFO_RX_BASE_ADDR, 0x00) != LORA_OK)
    return LORA_ERROR;

  if (sx127x_writeRegister(dev->hw, REG_FIFO_TX_BASE_ADDR, 0x00) != LORA_OK)
    return LORA_ERROR;

  // 10) Enter Standby
  if (sx127x_setMode(dev->hw, STDBY) != LORA_OK)
    return LORA_ERROR;

  LOG_INFO("LoRa-Module set up!");

  return LORA_OK;
}

sx127x_status_codes_t sx127x_getStatus(const lora_module_t *dev, uint8_t *values) {
  return sx127x_readRegister(dev->hw, REG_MODEM_STAT, values);
}

bool sx127x_isTransmitting(const lora_module_t *dev) {

  // read the REG_OP_MODE Register
  uint8_t reg;
  if (sx127x_readRegister(dev->hw, REG_OP_MODE, &reg) != LORA_OK) {
    LOG_ERROR("SPI read failed (REG_OP_MODE)"); 
    return false;
  }

  // check if it is in the TX Mode;
  if ((reg & LORA_MODE_MASK) == TRANSMIT) {
    return true;
  }

  return false;
}

sx127x_status_codes_t sx127x_beginPacket(const lora_module_t *dev) {

  if (sx127x_isTransmitting(dev)) {
    LOG_INFO("LoRa-Module transmitting, can't begin a new packet!"); 
    return LORA_BUSY;
  }

  // set the mode to stdby (idle)
  if (sx127x_setMode(dev->hw, STDBY) != LORA_OK) {
    LOG_ERROR("Can't set LoRa-Module to standby!"); 
    return LORA_BUSY;
  }

  // remove all old irq flags
  if (sx127x_writeRegister(dev->hw, REG_IRQ_FLAGS, 0xFF) != LORA_OK) {
    LOG_ERROR("Clearance of LoRa-IRQ flags failed"); 
    return LORA_SPI_FAIL;
  }

  // set the FIFO ptr to the beginning of its storage
  uint8_t regValue = 0x00;
  if (sx127x_readRegister(dev->hw, REG_FIFO_TX_BASE_ADDR, &regValue) != LORA_OK) {
    LOG_ERROR("Setting the Fifo TX base addr pointer failed!"); 
    return LORA_SPI_FAIL;
  }

  // set pointer value
  if (sx127x_writeRegister(dev->hw, REG_FIFO_ADDR_PTR, regValue) != LORA_OK) {
    LOG_ERROR("Setting the Fifo addr ptr failed!"); 
    return LORA_SPI_FAIL;
  }

  // Reset the current Payload length
  if (sx127x_writeRegister(dev->hw, REG_PAYLOAD_LENGTH, 0x00) != LORA_OK) {
    LOG_ERROR("Resetting the payload length failed!"); 
    return LORA_SPI_FAIL;
  }

  return LORA_OK;
}

sx127x_status_codes_t sx127x_endPacket(const lora_module_t *dev) {

  if (sx127x_writeRegister(dev->hw, REG_OP_MODE, LONG_RANGE_MODE_LORA_MODE | TRANSMIT) != LORA_OK) {
    LOG_ERROR("SPI write to LoRa-Module failed!"); 
    return LORA_SPI_FAIL;
  }

  uint8_t op;
  sx127x_readRegister(dev->hw, REG_OP_MODE, &op);

  if (dev->cfg->regModemConfig1.implicitHeaderModeOn) {
    // implicit header mode on so we have to set the payload length...
    if (sx127x_writeRegister(dev->hw, REG_PAYLOAD_LENGTH,
                             dev->cfg->payloadLength) != LORA_OK) {
      LOG_ERROR("Could not set the payload length!"); 
      return LORA_SPI_FAIL;
    }
  }

  if (dev->cfg->async){
    return LORA_OK;
  }

  // if not async we block here while waiting for the IRQ_Flag to clear
  uint32_t start = osKernelGetTickCount();
  uint8_t reg = 0x00;
  while (1) {

    uint8_t op = 0;
    uint8_t irq = 0;
    sx127x_readRegister(dev->hw, REG_OP_MODE, &op);
    sx127x_readRegister(dev->hw, REG_IRQ_FLAGS, &irq);
  
    if (sx127x_readRegister(dev->hw, REG_IRQ_FLAGS, &reg) != LORA_OK) {
      return LORA_SPI_FAIL;
    }

    if (reg & TX_DONE_MASK) {
      break; // TX done
    }

    if ((osKernelGetTickCount() - start) > 5000) {
      // clear the TX Done flag!
      sx127x_writeRegister(dev->hw, REG_IRQ_FLAGS, 0xFF);
      sx127x_setMode(dev->hw, STDBY);
      return LORA_TIMEOUT;
    }

    osDelay(10);
  }

  // clear the TX Done flag 
  if (sx127x_writeRegister(dev->hw, REG_IRQ_FLAGS, TX_DONE_MASK) != LORA_OK)
    return LORA_SPI_FAIL;

  if (sx127x_setMode(dev->hw, STDBY) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  return LORA_OK;
}

sx127x_status_codes_t sx127x_writeToPacket(const lora_module_t *dev, uint8_t *data,
                                           size_t size) {

  if (size == 0) {
    return LORA_OK;
  }

  sx127x_status_codes_t ret =
      sx127x_writeRegisterBurst(dev->hw, REG_FIFO, data, size);

  if (ret != LORA_OK) {
    return ret;
  }
  sx127x_writeRegisterBurst(dev->hw, REG_FIFO, data, size);

  uint8_t currentLen = 0;
  if (sx127x_readRegister(dev->hw, REG_PAYLOAD_LENGTH, &currentLen) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  currentLen += (uint8_t)size;
  if (sx127x_writeRegister(dev->hw, REG_PAYLOAD_LENGTH, currentLen) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  return LORA_OK;
}

sx127x_status_codes_t sx127x_prepareReception(const lora_module_t *dev,
                                              const sx127x_RegOpMode_Modes_t mode) {

  // Error check if the right mode was specified
  if (!(mode == RECEIVE_CONTINOUS || mode == RECEIVE_SINGLE)) {
    return LORA_ERROR;
  }

  // set the FIFO Pointer right
  uint8_t baseAddr = 0;
  if (sx127x_readRegister(dev->hw, REG_FIFO_RX_BASE_ADDR, &baseAddr) != LORA_OK) {
    return LORA_ERROR;
  }
  if (sx127x_writeRegister(dev->hw, REG_FIFO_ADDR_PTR, baseAddr) != LORA_OK) {
    return LORA_ERROR;
  }

  // clear all the flags
  const uint8_t clearMask = (1 << 7) | (1 << 6) | (1 << 5) | (1 << 4);
  sx127x_status_codes_t ret = LORA_OK;

  ret = sx127x_writeRegister(dev->hw, REG_IRQ_FLAGS, clearMask);
  if (ret != LORA_OK) {
    return LORA_ERROR;
  }

  // go into the right mode;
  if (sx127x_setMode(dev->hw, mode) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  return LORA_OK;
}

sx127x_status_codes_t sx127x_receiveSingle(const lora_module_t *dev,
                                           uint32_t timeout, uint8_t *data,
                                           uint8_t *size) {

  uint32_t elapsed = osKernelGetTickCount();
  uint8_t irq;

  while (1) {
    if (sx127x_readRegister(dev->hw, REG_IRQ_FLAGS, &irq) != LORA_OK)
      return LORA_SPI_FAIL;

    // Timeout (RxTimeout)
    if (irq & (1 << 7))
      return LORA_TIMEOUT;

    // Packet received
    if (irq & (1 << 6))
      break;

    if ((osKernelGetTickCount() - elapsed) > timeout) {
      return LORA_TIMEOUT;
    }
  }

  return sx127x_parsePacket(dev, size, data);
}

sx127x_status_codes_t
sx127x_receiveContinous(const lora_module_t *dev,
                        const sx127x_callbacks_t *callbacks, uint8_t *data,
                        uint8_t *size) {
  uint8_t irq;
  if (sx127x_readRegister(dev->hw, REG_IRQ_FLAGS, &irq) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  // no new packet
  if (!(irq & (1 << 6))) {
    return LORA_BUSY;
  }

  sx127x_status_codes_t status = sx127x_parsePacket(dev, size, data);
  if (status != LORA_OK) {
    return status;
  }

  // Invoke callback
  if (callbacks && callbacks->onReceive) {
    callbacks->onReceive(size, data);
  }

  return LORA_OK;
}

sx127x_status_codes_t sx127x_parsePacket(const lora_module_t *dev, uint8_t *size,
                                         uint8_t *data) {

  // read irq flags
  uint8_t irqFlags;
  if (sx127x_readRegister(dev->hw, REG_IRQ_FLAGS, &irqFlags) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  // CRC Error
  if (irqFlags & (1 << 5)) {
    sx127x_writeRegister(dev->hw, REG_IRQ_FLAGS, (1 << 5));
    return LORA_ERROR;
  }

  // check transaction complete?
  if (!(irqFlags & (1 << 6))) {
    return LORA_BUSY;
  }

  // read the number of bytes
  if (sx127x_readRegister(dev->hw, REG_RX_NB_BYTES, size) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  // set the FIFO Address to the right value;
  uint8_t fifoPtr;
  if (sx127x_readRegister(dev->hw, REG_FIFO_RX_CURRENT_ADDR, &fifoPtr) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  if (sx127x_writeRegister(dev->hw, REG_FIFO_ADDR_PTR, fifoPtr) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  // read payload from FIFO (burst)
  if (sx127x_readRegisterBurst(dev->hw, REG_FIFO, data, *size) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  // clear the RX_Done flag
  if (sx127x_writeRegister(dev->hw, REG_IRQ_FLAGS, RXDONE_MASK) != LORA_OK) {
    return LORA_SPI_FAIL;
  }

  return LORA_OK;
}