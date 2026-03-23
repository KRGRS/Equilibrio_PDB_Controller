/**
 * @file dev_sx127x.h
 * @author XXXXX 
 * @brief Header file: for the M0XX-V11 LoRa Module with the sx127x chip
 * @version 0.1
 * @date 2025-11-14
 *
 * @copyright Copyright (c) 2025
 *
 */

#ifndef LORA_SX127X_H
#define LORA_SX127X_H

#include "stm32l4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* REGISTER AND DEFINITIONS */
#define REG_FIFO 0x00
#define REG_OP_MODE 0x01

#define REG_FR_MSB 0x06
#define REG_FR_MID 0x07
#define REG_FR_LSB 0x08

#define REG_PA_CONFIG 0x09
#define REG_OCP 0x0b
#define REG_LNA 0x0c

#define REG_FIFO_ADDR_PTR 0x0d
#define REG_FIFO_TX_BASE_ADDR 0x0e
#define REG_FIFO_RX_BASE_ADDR 0x0f
#define REG_FIFO_RX_CURRENT_ADDR 0x10

#define REG_IRQ_FLAGS_MASK 0x11
#define REG_IRQ_FLAGS 0x12

#define REG_RX_NB_BYTES 0x13
#define REG_MODEM_STAT 0x18
#define REG_PKT_SNR_VALUE 0x19
#define REG_PKT_RSSI_VALUE 0x1a
#define REG_RSSI_VALUE 0x1b
#define REG_HOP_CHANNEL 0x1C
#define REG_MODEM_CONFIG_1 0x1D
#define REG_MODEM_CONFIG_2 0x1E
#define REG_SYMB_TIMEOUT_LSB 0x1F

#define REG_PREAMBLE_MSB 0x20
#define REG_PREAMBLE_LSB 0x21
#define REG_PAYLOAD_LENGTH 0x22
#define REG_MAX_PAYLOAD_LENGTH 0x23

#define REG_MODEM_CONFIG_3 0x26
#define REG_FREQ_ERROR_MSB 0x28
#define REG_FREQ_ERROR_MID 0x29
#define REG_FREQ_ERROR_LSB 0x2A
#define REG_RSSI_WIDEBAND 0x2C
#define REG_DETECTION_OPTIMIZE 0x31
#define REG_INVERTIQ 0x33
#define REG_DETECTION_THRESHOLD 0x37
#define REG_SYNC_WORD 0x39
#define REG_INVERTIQ2 0x3b

#define REG_DIO_MAPPING_1 0x40
#define REG_VERSION 0x42
#define REG_PA_DAC 0x4d

/* END OF REGISTERS */

#define SPI_READ_MASK_8BIT 0x7F
#define SPI_WRITE_MASK_8BIT 0x80
#define SPI_RST_DELAY_MS 50U

typedef enum {
  SLEEP = 0,
  STDBY = 1,
  FREQ_SYNTHESIS_TX = 2,
  TRANSMIT = 3,
  FREQ_SYNTHESIS_RX = 4,
  RECEIVE_CONTINOUS = 5,
  RECEIVE_SINGLE = 6,
  CHANNEL_ACTIVITY_DETECTION = 7
} sx127x_RegOpMode_Modes_t;

typedef struct {
  uint8_t longRangeMode;
  uint8_t accessSharedRegister;
  uint8_t lowFrequencyModeOn;
  sx127x_RegOpMode_Modes_t mode;
} sx127x_RegOpMode_t;

typedef struct {
  uint8_t paSelect;
  uint8_t maxPower;
  uint8_t outputPower;
} sx127x_RegPaConfig_t;

typedef struct {
  uint8_t LnaGain;
  uint8_t LnaBoostLf;
  uint8_t LnaBoostHf;
} sx127x_RegLna_t;

typedef struct {
  uint8_t bw;
  uint8_t codingRate;
  uint8_t implicitHeaderModeOn;
} sx127x_RegModemConfig1_t;

typedef struct {
  uint8_t spreadingFactor;
  uint8_t txContinousMode;
  uint8_t rxPayloadCrcOn;
  uint16_t symbTimeout; /* 10-bit symbol timeout: upper 2 bits go into RegModemConfig2 bits[1:0], low 8 bits into RegSymbTimeoutLSB (0x1F) */
} sx127x_RegModemConfig2_t;

typedef struct {
  uint8_t lowDataRateOptimize;
  uint8_t agcAutoOn;
} sx127x_RegModemConfig3_t;

typedef struct {
  SPI_HandleTypeDef *spi;

  GPIO_TypeDef *nssPort;
  uint16_t nssPin;

  GPIO_TypeDef *rstPort;
  uint16_t rstPin;

  GPIO_TypeDef *irqPort;
  uint16_t irqPin;
} sx127x_bus_t; 

typedef enum {
  LORA_OK = 0,
  LORA_ERROR = 1,
  LORA_BUSY = 2,
  LORA_SPI_FAIL = 3,
  LORA_TIMEOUT = 4,
} sx127x_status_codes_t;

/* END OF Definitions*/

/**
 * @brief Reads a single byte from a register of the sx127x
 *
 * @param dev
 * @param addr
 * @param value
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_readRegister(const sx127x_bus_t *dev, const uint8_t addr,
                                   uint8_t *value);

/**
 * @brief Reads multiple bytes from the specified register
 *
 * @param dev
 * @param addr
 * @param buffer
 * @param size
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_readRegisterBurst(const sx127x_bus_t *dev,
                                        const uint8_t addr, uint8_t *buffer,
                                        const size_t size);

/**
 * @brief Writes a single byte to a register of the sx127x
 *
 * @param dev
 * @param addr
 * @param value
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_writeRegister(const sx127x_bus_t *dev, const uint8_t addr,
                                    const uint8_t value);

/**
 * @brief Writes multiple bytes to the specific register (auto increments)
 *
 * @param dev
 * @param addr
 * @param buffer
 * @param size
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_writeRegisterBurst(const sx127x_bus_t *dev,
                                         const uint8_t addr,
                                         const uint8_t *buffer,
                                         const size_t size);

/**
 * @brief Resets the dev device
 *
 * @param dev
 * @return Status_Codes_t
 */
void sx127x_reset(const sx127x_bus_t *dev);

/**
 * @brief Set the register OpMode (0x01)
 *
 * @param dev
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setOpMode_reg(const sx127x_bus_t *dev, const sx127x_RegOpMode_t *cfg);

/**
 * @brief Set the Frequency registers
 *
 * @param dev
 * @param frequency
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setFrequency(const sx127x_bus_t *dev,
                                   const uint32_t frequency);

/**
 * @brief sets the PA (Power Amplifier) Config register
 *
 * @param dev
 * @param cfg
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setPAConfig_reg(const sx127x_bus_t *dev,
                                  const sx127x_RegPaConfig_t *cfg);

/**
 * @brief Set the Mode of the dev Modules
 *
 * @param dev
 * @param mode
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setMode(const sx127x_bus_t *dev,
                              const sx127x_RegOpMode_Modes_t mode);

/**
 * @brief Set the transmitting power:
 * Pmax = 10.8 + 0.6 * MaxPower (dBm)
 * P(out) = Pmax-(15-OutputPower) if PaSelect=0
 * P(out) = 17 - (15-OutputPower) if PaSelect=1
 *
 * @param dev
 * @param maxPower (3 bit value)
 * @param outputPower (3 bit value)
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setTransmittingPower(const sx127x_bus_t *dev,
                                           const uint8_t maxPower,
                                           const uint8_t outputPower);

/**
 * @brief Sets the overcurrent Protection configs
 * 0 -> OCP disabled, 1 -> OCP enabled
 * trim: see datasheet
 * @param dev
 * @param ocpOn
 * @param ocpTrim
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setOCP(const sx127x_bus_t *dev, const uint8_t ocpOn,
                             const uint8_t ocpTrim);

/**
 * @brief sets the low noise amplifier configs
 *
 * @param dev
 * @param cfg
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setLNA(const sx127x_bus_t *dev, const sx127x_RegLna_t *cfg);

/**
 * @brief Set the Reg Modem Config 1
 *
 * @param dev
 * @param cfg
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setRegModemConfig1(const sx127x_bus_t *dev,
                                         const sx127x_RegModemConfig1_t *cfg);

/**
 * @brief Set the Reg Modem Config 2
 *
 * @param dev
 * @param cfg
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setRegModemConfig2(const sx127x_bus_t *dev,
                                         const sx127x_RegModemConfig2_t *cfg);

/**
 * @brief Set the Reg Modem Config 3
 *
 * @param dev
 * @param cfg
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_setRegModemConfig3(const sx127x_bus_t *dev,
                                         const sx127x_RegModemConfig3_t *cfg);


/**
 * @brief Gets the Received Signal strenth indicator of the last received packet 
 * 
 * @param dev 
 * @return sx127x_status_codes_t 
 */
sx127x_status_codes_t sx127x_getPacketRSSI(const sx127x_bus_t *dev, int16_t *rssi);


/**
 * @brief Gets the current RSSI 
 * 
 * @param dev 
 * @param rssi 
 * @return sx127x_status_codes_t 
 */
sx127x_status_codes_t sx127x_getCurrentRSSI(const sx127x_bus_t *dev, int16_t *rssi); 

/**
 * @brief Gets the Signal to noise ratio 
 * 
 * @param dev 
 * @param snr 
 * @return sx127x_status_codes_t 
 */
sx127x_status_codes_t sx127x_getPacketSNR(const sx127x_bus_t *dev, float *snr); 

/**
 * @brief Tests the connection by reading the Version register and compares it to the right value
 * 
 * @param dev 
 * @return sx127x_status_codes_t 
 */
sx127x_status_codes_t sx127x_who_am_i(const sx127x_bus_t *dev, bool reset); 

/**
 * @brief Read and print a set of diagnostic registers for the device.
 * Useful for debugging TX/RX issues; prints register values via `printf`.
 *
 * @param dev device handle
 * @return sx127x_status_codes_t
 */
sx127x_status_codes_t sx127x_dumpRegisters(const sx127x_bus_t *dev);

#endif //DEV_SX127X_H