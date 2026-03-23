/**
 * @file lora_radio.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-22
 * 
 * @copyright Copyright (c) 2026
 * 
 */
 #ifndef LORA_RADIO_H
 #define LORA_RADIO_H

 #include "stm32l4xx_hal.h"
 #include "sx127x.h"

 // place for masking macros etc.
 #define RXTIMEOUT_MASK (1U << 7)
 #define RXDONE_MASK (1U << 6)
 #define PAYLOAD_CRC_ERROR_MASK (1U << 5)
 #define VALID_HEADER_MASK (1U << 4)
 #define TX_DONE_MASK (1U << 3)
 #define CAD_DONE_MASK (1U << 2)
 #define FHSS_CHANGE_CHANNEL_MASK (1U << 1)
 #define CAD_DETECTED_MASK (1U) 
 #define LORA_MODE_MASK (0x07)

 #define LONG_RANGE_MODE_LORA_MODE (0x80)
 #define NULL_REG (0x00)

 typedef struct {
  sx127x_RegOpMode_t regOpMode;
  sx127x_RegPaConfig_t regPaConfig;
  sx127x_RegLna_t regLna;
  sx127x_RegModemConfig1_t regModemConfig1;
  sx127x_RegModemConfig2_t regModemConfig2;
  sx127x_RegModemConfig3_t regModemConfig3;
  uint32_t frequency;
  uint8_t ocpOn;
  uint8_t ocpTrim;
  bool async;
  uint8_t payloadLength; // only used in implicit header mode
  uint8_t syncWord; 
} sx127x_config_t;

typedef struct {
  void (*onReceive)(uint8_t *packetSize, uint8_t *ptrToBuffer); 
  void (*onRxError)(void); 
} sx127x_callbacks_t; 

typedef struct {
  sx127x_bus_t *hw; 
  sx127x_callbacks_t *callbacks; 
  sx127x_config_t *cfg; 
} lora_module_t;

/**
 * @brief initalizes the sx127x with the config.
 *
 * @param dev
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_init(const lora_module_t *dev);

/**
 * @brief Returns the Status register (RegModemStat 0x18)
 *
 * @param dev
 * @return uint8_t
 */
sx127x_status_codes_t sx127x_getStatus(const lora_module_t *dev, uint8_t *values);

/**
 * @brief Returns True if dev-Module is transmitting
 *
 * @param dev
 * @return Status_Codes_t
 */
bool sx127x_isTransmitting(const lora_module_t *dev);

/**
 * @brief Starts a transmitting packet.
 *
 * @param dev
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_beginPacket(const lora_module_t *dev);

/**
 * @brief Ends a packet for transmitting;
 *
 * @param dev
 * @param async
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_endPacket(const lora_module_t *dev);

/**
 * @brief Writes the specified value to the FIFO for transmitting
 *
 * @param dev
 * @param data
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_writeToPacket(const lora_module_t *dev, uint8_t *data,
                                    size_t size);

/**
 * @brief Sets up the device for receiving packets
 *
 * @param dev
 * @param mode either Single or Continuous
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_prepareReception(const lora_module_t *dev,
                                       const sx127x_RegOpMode_Modes_t mode);

/**
 * @brief  Function to receive one packet. (BLOCKING) 
 * The amount of received bytes has to be clear here! 
 *
 * @param dev
 * @param timeout
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_receiveSingle(const lora_module_t *dev, uint32_t timeout, uint8_t *data, uint8_t *size);

/**
 * @brief Receives continously packets until mode changes 
 * 
 * @param dev 
 * @return Status_Codes_t 
 */
sx127x_status_codes_t sx127x_receiveContinous(const lora_module_t *dev, const sx127x_callbacks_t *callbacks, uint8_t *data, uint8_t *size); 

/**
 * @brief Parses the received packet; !! The array given to data must be the same size as we expect to receive! 
 *
 * @param dev
 * @return Status_Codes_t
 */
sx127x_status_codes_t sx127x_parsePacket(const lora_module_t *dev, uint8_t *size, uint8_t *data);


 #endif //LORA_RADIO_H