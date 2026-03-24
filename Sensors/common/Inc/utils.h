/**
 * @file utils.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-21
 * 
 * @copyright Copyright (c) 2026
 * 
 */
 #ifndef UTILS_H 
 #define UTILS_H 

#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_i2c.h"
#include <stdint.h>

#define BYTE_HI(x) ((uint8_t)(((x) >> 8) & 0xFF))
 #define BYTE_LO(x) ((uint8_t)((x) & 0xFF))

 #define I2C_16T_TIMEOUT 100U

 /**
  * @brief 
  * 
  * @param i2c 
  * @param dev_addr 
  * @param reg 
  * @param value 
  * @return uint8_t 
  */
 uint8_t i2c_write_reg8(I2C_HandleTypeDef * i2c, const uint8_t dev_addr, const uint8_t reg, const uint8_t value); 

 /**
  * @brief 
  * 
  * @param i2c 
  * @param dev_addr 
  * @param reg 
  * @param value 
  * @return uint8_t 
  */
 uint8_t i2c_read_reg8(I2C_HandleTypeDef* i2c, const uint8_t dev_addr, const uint8_t reg, uint8_t* value); 

 /**
  * @brief 
  * 
  * @param i2c 
  * @param dev_addr 
  * @param reg 
  * @param value 
  * @return uint8_t 
  */
 uint8_t i2c_write_reg16(I2C_HandleTypeDef *i2c, const uint16_t dev_addr, const uint8_t reg, const uint16_t value);
 
 /**
  * @brief 
  * 
  * @param i2c 
  * @param dev_addr 
  * @param reg 
  * @param value 
  * @return uint8_t 
  */
 uint8_t i2c_read_reg16(I2C_HandleTypeDef *i2c, const uint16_t dev_addr, const uint8_t reg, uint16_t *value); 

  /**
  * @brief 
  * 
  * @param i2c 
  * @param dev_addr 
  * @param reg 
  * @param value 
  * @return uint8_t 
  */
 uint8_t i2c_read_reg24(I2C_HandleTypeDef *i2c, const uint16_t dev_addr, const uint8_t reg, uint32_t *value); 

 #endif // UTILS_H