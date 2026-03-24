#include "utils.h"
#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_i2c.h"
#include <stdint.h>
#include "debug_log.h"

uint8_t i2c_write_reg8(I2C_HandleTypeDef * i2c, const uint8_t dev_addr, const uint8_t reg, const uint8_t value){
    uint8_t payload[2] = {
        reg, 
        value
    }; 

    return (HAL_I2C_Master_Transmit(i2c, dev_addr, payload, 2, I2C_16T_TIMEOUT) == HAL_OK) ? 0: 1; 
}

uint8_t i2c_read_reg8(I2C_HandleTypeDef* i2c, const uint8_t dev_addr, const uint8_t reg, uint8_t* value){
    
    if (HAL_I2C_Mem_Read(i2c, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, value, 1, I2C_16T_TIMEOUT) != HAL_OK) {
        LOG_ERROR("I2C read of device: 0x%02X failed", dev_addr);
        return 1;
    }

    return 0;
}; 

uint8_t i2c_write_reg16(I2C_HandleTypeDef *i2c, const uint16_t dev_addr, const uint8_t reg, const uint16_t value){

    uint8_t payload[3] = {
        reg, 
        BYTE_HI(value), 
        BYTE_LO(value)
    }; 

    return (HAL_I2C_Master_Transmit(i2c, dev_addr, payload, 3, I2C_16T_TIMEOUT) == HAL_OK) ? 0 : 1; 
}; 

uint8_t i2c_read_reg16(I2C_HandleTypeDef *i2c, const uint16_t dev_addr, const uint8_t reg, uint16_t *value){ 

    uint8_t rx[2];

    if (HAL_I2C_Mem_Read(i2c, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, rx, 2, I2C_16T_TIMEOUT) != HAL_OK) {
        LOG_ERROR("I2C read of device: 0x%02X failed", dev_addr);
        return 1;
    }

    *value = ((uint16_t)rx[0] << 8) | rx[1];
    return 0;
}; 

uint8_t i2c_read_reg24(I2C_HandleTypeDef *i2c, const uint16_t dev_addr, const uint8_t reg, uint32_t *value){
    
    uint8_t rx[3];

    if (HAL_I2C_Mem_Read(i2c, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, rx, 3, I2C_16T_TIMEOUT) != HAL_OK) {
        LOG_ERROR("I2C read of device: 0x%02X failed", dev_addr);
        return 1;
    }

    *value = ((uint32_t)rx[0] << 16) | ((uint32_t)rx[1] << 8) | ((uint32_t)rx[2]);
    return 0;
}