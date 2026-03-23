#include "sx127x.h"
#include "cmsis_os2.h"
#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_def.h"
#include "stm32l4xx_hal_gpio.h"
#include "stm32l4xx_hal_spi.h"
#include "debug_log.h"
#include <stdint.h>
#include <stdio.h>

sx127x_status_codes_t sx127x_readRegister(const sx127x_bus_t *dev,
                                          const uint8_t addr, uint8_t *value) {
  uint8_t tx[2];
  uint8_t rx[2] = {0};

  // Build read address (MSB = 0 for read) and a dummy byte to clock data out
  tx[0] = addr & SPI_READ_MASK_8BIT;
  tx[1] = 0x00;

  // Assert CS
  HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_RESET);

  // Transmit and Receive the bytes.
  if (HAL_SPI_TransmitReceive(dev->spi, tx, rx, 2, HAL_MAX_DELAY) !=
      HAL_OK) {

    LOG_ERROR("SPI read to LoRa-Module 0x%02X failed! (NSS: %u)", addr, dev->nssPin);
      
    // deassert CS
    HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_SET);
    return LORA_SPI_FAIL;
  }

  // deassert CS
  HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_SET);

  // set the right value (1. received is just garbage).
  *value = rx[1];

  return LORA_OK;
}

sx127x_status_codes_t sx127x_readRegisterBurst(const sx127x_bus_t *dev,
                                               const uint8_t addr,
                                               uint8_t *buffer,
                                               const size_t size) {
  if (size == 0) {
    LOG_WARN("SPI read Buffer is empty"); 
    return LORA_OK;
  }

  // build up rx and tx buffer
  size_t total = size + 1;
  uint8_t txBuf[total];
  uint8_t rxBuf[total];

  // prevent not initalized error
  txBuf[0] = addr & SPI_READ_MASK_8BIT;
  for (size_t i = 1; i < total; ++i)
    txBuf[i] = 0x00;

  // assert CS
  HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_RESET);

  // try to transmit / receive payload
  if (HAL_SPI_TransmitReceive(dev->spi, txBuf, rxBuf, (uint16_t)total,
                              HAL_MAX_DELAY) != HAL_OK) {
    
    LOG_ERROR("SPI read to LoRa-Module 0x%02X failed! (NSS: %u)", addr, dev->nssPin);
    
    // deassert chipselect
    HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_SET);
    return LORA_SPI_FAIL;
  }

  // deassert chipselect
  HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_SET);

  //  copy received payload (skip first byte)
  for (size_t i = 0; i < size; ++i) {
    buffer[i] = rxBuf[i + 1];
  }

  return LORA_OK;
}

sx127x_status_codes_t sx127x_writeRegister(const sx127x_bus_t *dev,
                                           const uint8_t addr,
                                           const uint8_t value) {
  // build payload
  uint8_t tx[2];
  tx[0] = addr | SPI_WRITE_MASK_8BIT;
  tx[1] = value;

  // assert CS
  HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_RESET);

  // transmit the payload
  if (HAL_SPI_Transmit(dev->spi, tx, 2, HAL_MAX_DELAY) != HAL_OK) {
    
    LOG_ERROR("SPI transmit to LoRa-Module 0x%02X failed! (NSS: %u)", addr, dev->nssPin);

    // deassert CS
    HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_SET);
    return LORA_SPI_FAIL;
  }

  // deassert CS
  HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_SET);

  return LORA_OK;
}

sx127x_status_codes_t sx127x_writeRegisterBurst(const sx127x_bus_t *dev,
                                                const uint8_t addr,
                                                const uint8_t *buffer,
                                                const size_t size) {
  // build up payload
  size_t total = size + 1;
  uint8_t txBuf[total];
  txBuf[0] = addr | SPI_WRITE_MASK_8BIT;

  // prevent no init error
  for (size_t i = 0; i < size; ++i)
    txBuf[i + 1] = buffer[i];

  // assert CS
  HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_RESET);

  // transmit everything
  if (HAL_SPI_Transmit(dev->spi, txBuf, (uint16_t)total, HAL_MAX_DELAY) !=
      HAL_OK) {
    
    LOG_ERROR("SPI read to LoRa-Module 0x%02X failed! (NSS: %u)", addr, dev->nssPin);
    
    // deassert CS
    HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_SET);
    return LORA_SPI_FAIL;
  }

  // deassert CS
  HAL_GPIO_WritePin(dev->nssPort, dev->nssPin, GPIO_PIN_SET);

  return LORA_OK;
}

void sx127x_reset(const sx127x_bus_t *dev) {
  HAL_GPIO_WritePin(dev->rstPort, dev->rstPin, GPIO_PIN_RESET);
  osDelay(SPI_RST_DELAY_MS); 
  HAL_GPIO_WritePin(dev->rstPort, dev->rstPin, GPIO_PIN_SET);
  osDelay(SPI_RST_DELAY_MS);
}

sx127x_status_codes_t sx127x_setOpMode_reg(const sx127x_bus_t *dev,
                                       const sx127x_RegOpMode_t *cfg) {

  // read the current RegOpMode state
  uint8_t reg;
  sx127x_status_codes_t ret = sx127x_readRegister(dev, REG_OP_MODE, &reg);

  if (ret != LORA_OK) {
    LOG_ERROR("SPI read to LoRa-Module failed (OP_MODE)");
    return ret;
  }

  // put device in sleep to enable writing to all register
  reg &= ~(0x7);
  ret = sx127x_writeRegister(dev, REG_OP_MODE, reg);

  if (ret != LORA_OK) {
    LOG_ERROR("SPI write to LoRa-Module failed (OP_MODE)");
    return ret;
  }

  // build up the bitmask
  reg = 0x00;
  reg |= (cfg->longRangeMode << 7);
  reg |= (cfg->accessSharedRegister << 6);
  reg |= (cfg->lowFrequencyModeOn << 3);
  reg |= cfg->mode;

  ret = sx127x_writeRegister(dev, REG_OP_MODE, reg);

  return ret;
}

sx127x_status_codes_t sx127x_setMode(const sx127x_bus_t *dev,
                                     sx127x_RegOpMode_Modes_t mode) {
  uint8_t op;
  if (sx127x_readRegister(dev, REG_OP_MODE, &op) != LORA_OK){
    LOG_ERROR("SPI read of LoRa-Module failed (MODE)");
    return LORA_SPI_FAIL;
  }

  op &= 0xF8;
  op |= (mode & 0x07);

  return sx127x_writeRegister(dev, REG_OP_MODE, op);
};

sx127x_status_codes_t sx127x_setFrequency(const sx127x_bus_t *dev,
                                          const uint32_t frequency) {

  /* FRF = frequency * 2^19 / 32e6
   * Use 64-bit math to avoid overflow and correct the previous wrong shift. */
  uint64_t frf = ((uint64_t)frequency << 19) / 32000000ULL;

  sx127x_status_codes_t ret =
      sx127x_writeRegister(dev, REG_FR_MSB, (uint8_t)(frf >> 16));
  if (ret != LORA_OK) {
    LOG_ERROR("SPI write to LoRa-Module failed (frequency)"); 
    return ret;
  }

  ret = sx127x_writeRegister(dev, REG_FR_MID, (uint8_t)(frf >> 8));
  if (ret != LORA_OK) {
    LOG_ERROR("SPI write to LoRa-Module failed (frequency)"); 
    return ret;
  }

  ret = sx127x_writeRegister(dev, REG_FR_LSB, (uint8_t)frf);
  if (ret != LORA_OK) {
    LOG_ERROR("SPI write to LoRa-Module failed (frequency)"); 
    return ret;
  }

  return ret;
}

sx127x_status_codes_t sx127x_setPAConfig_reg(const sx127x_bus_t *dev,
                                         const sx127x_RegPaConfig_t *cfg) {

  // create the bitmask
  uint8_t bitmask = 0x00;
  bitmask |= (cfg->paSelect << 7);
  bitmask |= (cfg->maxPower << 4);
  bitmask |= (cfg->outputPower << 0);

  return sx127x_writeRegister(dev, REG_PA_CONFIG, bitmask);
}

sx127x_status_codes_t sx127x_setTransmittingPower(const sx127x_bus_t *dev,
                                                  const uint8_t maxPower,
                                                  const uint8_t outputPower) {

  // error check the values
  if (maxPower > 0x3 || outputPower > 0x3) {
    LOG_ERROR("Transmitting Power isn't not in the range (maxPower: %d), (outputPower: %d)", maxPower, outputPower); 
    return LORA_ERROR;
  }

  uint8_t currentReg;
  sx127x_status_codes_t ret =
      sx127x_readRegister(dev, REG_PA_CONFIG, &currentReg);

  if (ret != LORA_OK) {
    LOG_ERROR("SPI read failed of REG_PA_CONFIG"); 
    return ret;
  }

  // clear the values which we want
  currentReg &= ~(0x7);

  currentReg |= (maxPower << 4); // set maxPower
  currentReg |= outputPower;     // select ouput power;

  return sx127x_writeRegister(dev, REG_PA_CONFIG, currentReg);
}

sx127x_status_codes_t sx127x_setOCP(const sx127x_bus_t *dev, const uint8_t ocpOn,
                                    const uint8_t ocpTrim) {

  uint8_t reg = 0x00;

  reg |= (ocpOn << 5);
  reg |= (ocpTrim << 0);

  return sx127x_writeRegister(dev, REG_OCP, reg);
}

sx127x_status_codes_t sx127x_setLNA(const sx127x_bus_t *dev, const sx127x_RegLna_t *cfg) {

  // create bitmask
  uint8_t reg = 0x00;

  reg |= (cfg->LnaGain << 5);
  reg |= (cfg->LnaBoostLf << 3);
  reg |= (cfg->LnaBoostHf << 0);

  return sx127x_writeRegister(dev, REG_LNA, reg);
}

sx127x_status_codes_t sx127x_setRegModemConfig1(const sx127x_bus_t *dev,
                                                const sx127x_RegModemConfig1_t *cfg) {

  // bitmask
  uint8_t reg = 0x00;

  reg |= (cfg->bw << 4);
  reg |= (cfg->codingRate << 1);
  reg |= (cfg->implicitHeaderModeOn << 0);

  return sx127x_writeRegister(dev, REG_MODEM_CONFIG_1, reg);
}

sx127x_status_codes_t sx127x_setRegModemConfig2(const sx127x_bus_t *dev,
                                                const sx127x_RegModemConfig2_t *cfg) {

  // build RegModemConfig2 carefully: symbTimeout is split across
  // RegModemConfig2[1:0] and RegSymbTimeoutLsb (0x1F). Mask inputs to their
  // valid bit widths.
  uint8_t reg = 0x00;

  reg |= ((cfg->spreadingFactor & 0x0F) << 4);
  reg |= ((cfg->txContinousMode & 0x01) << 3);
  reg |= ((cfg->rxPayloadCrcOn & 0x01) << 2);
  /* upper two bits of symbTimeout go into bits [1:0] of this register */
  reg |= (uint8_t)((cfg->symbTimeout >> 8) & 0x03);

  sx127x_status_codes_t ret =
      sx127x_writeRegister(dev, REG_MODEM_CONFIG_2, reg);
  if (ret != LORA_OK) {
    LOG_ERROR("SPI read failed of REG_MODEM_CONFIG_2"); 
    return ret;
  }

  /* write low 8 bits of symbol timeout into RegSymbTimeoutLsb (0x1F) */
  ret = sx127x_writeRegister(dev, REG_SYMB_TIMEOUT_LSB,
                             (uint8_t)(cfg->symbTimeout & 0xFF));
  return ret;
}

sx127x_status_codes_t sx127x_setRegModemConfig3(const sx127x_bus_t *dev,
                                                const sx127x_RegModemConfig3_t *cfg) {

  uint8_t reg = 0x00;

  reg |= (cfg->lowDataRateOptimize << 3);
  reg |= (cfg->agcAutoOn << 2);

  return sx127x_writeRegister(dev, REG_MODEM_CONFIG_3, reg);
}


sx127x_status_codes_t sx127x_getPacketRSSI(const sx127x_bus_t *dev, int16_t *rssi) {
  uint8_t raw;

  if (sx127x_readRegister(dev, REG_PKT_RSSI_VALUE, &raw) != LORA_OK) {
    LOG_ERROR("Read of SPI packet failed (Packet RSSI)"); 
    return LORA_SPI_FAIL;
  }

  *rssi = (int16_t)raw - 157;

  return LORA_OK;
}

sx127x_status_codes_t sx127x_getCurrentRSSI(const sx127x_bus_t *dev,
                                            int16_t *rssi) {
  uint8_t raw;

  if (sx127x_readRegister(dev, REG_RSSI_VALUE, &raw) != LORA_OK){
    LOG_ERROR("Read of SPI packet failed (current RSSI)"); 
    return LORA_SPI_FAIL;
  }

  *rssi = (int16_t)raw - 157;

  return LORA_OK;
}

sx127x_status_codes_t sx127x_getPacketSNR(const sx127x_bus_t *dev, float *snr) {
  uint8_t raw;

  if (sx127x_readRegister(dev, REG_PKT_SNR_VALUE, &raw) != LORA_OK){
    LOG_ERROR("Read of SPI packet failed (packet SNR)"); 
    return LORA_SPI_FAIL;
  }; 

  int8_t snrRaw = (int8_t)raw;

  *snr = (float)snrRaw / 4.0f;

  return LORA_OK;
}

sx127x_status_codes_t sx127x_who_am_i(const sx127x_bus_t *dev, bool reset) {
  // make a device reset
  if (reset) {
    sx127x_reset(dev);
    LOG_INFO("LoRa-Module was reset!"); 
  }

  uint8_t data = 0;
  sx127x_status_codes_t ret = sx127x_readRegister(dev, REG_VERSION, &data);

  if (ret != LORA_OK) {
    LOG_ERROR("SPI read failed (reg_version)"); 
    return LORA_ERROR;
  }

  if (data != 0x12) {
    LOG_ERROR("Mismatch between register value and expected value"); 
    return LORA_ERROR;
  }

  return LORA_OK;
}

sx127x_status_codes_t sx127x_dumpRegisters(const sx127x_bus_t *dev) {
  uint8_t v;
  sx127x_status_codes_t ret = LORA_OK;

  struct {
    const char *name;
    uint8_t reg;
  } regs[] = {
      {"REG_VERSION", REG_VERSION},
      {"REG_OP_MODE", REG_OP_MODE},
      {"REG_FR_MSB", REG_FR_MSB},
      {"REG_FR_MID", REG_FR_MID},
      {"REG_FR_LSB", REG_FR_LSB},
      {"REG_DIO_MAPPING_1", REG_DIO_MAPPING_1},
      {"REG_IRQ_FLAGS", REG_IRQ_FLAGS},
      {"REG_MODEM_CONFIG_1", REG_MODEM_CONFIG_1},
      {"REG_MODEM_CONFIG_2", REG_MODEM_CONFIG_2},
      {"REG_MODEM_CONFIG_3", REG_MODEM_CONFIG_3},
      {"REG_SYNC_WORD", REG_SYNC_WORD},
      {"REG_PA_CONFIG", REG_PA_CONFIG},
      {"REG_OCP", REG_OCP},
      {"REG_LNA", REG_LNA},
      {"REG_FIFO_TX_BASE_ADDR", REG_FIFO_TX_BASE_ADDR},
      {"REG_FIFO_RX_BASE_ADDR", REG_FIFO_RX_BASE_ADDR},
      {"REG_FIFO_ADDR_PTR", REG_FIFO_ADDR_PTR},
      {"REG_PAYLOAD_LENGTH", REG_PAYLOAD_LENGTH},
      {"REG_RX_NB_BYTES", REG_RX_NB_BYTES},
      {"REG_FIFO_RX_CURRENT_ADDR", REG_FIFO_RX_CURRENT_ADDR},
      {"REG_PKT_SNR_VALUE", REG_PKT_SNR_VALUE},
      {"REG_PKT_RSSI_VALUE", REG_PKT_RSSI_VALUE},
      {"REG_RSSI_VALUE", REG_RSSI_VALUE},
  };

  LOG_DEBUG("--- SX127x Register Dump ---\r\n");
  for (size_t i = 0; i < sizeof(regs) / sizeof(regs[0]); ++i) {
    if (sx127x_readRegister(dev, regs[i].reg, &v) != LORA_OK) {
      LOG_ERROR("%s (0x%02X): <SPI_FAIL>\r\n", regs[i].name, regs[i].reg);
      ret = LORA_SPI_FAIL;
      continue;
    }
    LOG_DEBUG("%s (0x%02X): 0x%02X\r\n", regs[i].name, regs[i].reg, v);
  }
  LOG_DEBUG("----------------------------\r\n");

  return ret;
}
