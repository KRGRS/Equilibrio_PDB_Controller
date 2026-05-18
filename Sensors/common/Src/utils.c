#include "utils.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_i2c.h"
#include <stdint.h>
#include "debug_log.h"
#include "cmsis_os2.h"

uint8_t i2c_write_reg8(I2C_HandleTypeDef * i2c, const uint8_t dev_addr, const uint8_t reg, const uint8_t value){
    uint8_t payload[2] = {
        reg, 
        value
    }; 

    return (HAL_I2C_Master_Transmit(i2c, dev_addr, payload, 2, I2C_16T_TIMEOUT) == HAL_OK) ? 0: 1; 
}

uint8_t i2c_read_reg8(I2C_HandleTypeDef* i2c, const uint8_t dev_addr, const uint8_t reg, uint8_t* value){
    
    return (HAL_I2C_Mem_Read(i2c, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, value, 1, I2C_16T_TIMEOUT) != HAL_OK) ? 0: 1; 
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
    HAL_StatusTypeDef st = HAL_I2C_Mem_Read(i2c, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, rx, 2, I2C_16T_TIMEOUT);

    if (st != HAL_OK) {

    	uint32_t err = HAL_I2C_GetError(i2c);

    	LOG_ERR("i2c_mem_read_failed;dev=0x%02X;reg=0x%02X;status=%d;err=0x%08lX",
    	                dev_addr,
    	                reg,
    	                st,
    	                err);
        return 1;
    }

	//uint8_t reg = 0x3E;
	//uint8_t rx[2];

	//HAL_StatusTypeDef st;

	//st = HAL_I2C_Master_Transmit(i2c, 0x8E, &reg, 1, 100);
	//LOG_TASK("i2c_tx_reg;st=%d;err=0x%08lX", st, HAL_I2C_GetError(i2c));

	//osDelay(1);

	//st = HAL_I2C_Master_Receive(i2c, 0x8E, rx, 2, 100);
	//LOG_TASK("i2c_rx;st=%d;err=0x%08lX;rx=%02X%02X", st, HAL_I2C_GetError(i2c), rx[0], rx[1]);

    *value = ((uint16_t)rx[0] << 8) | rx[1];
    return 0;
}; 

uint8_t i2c_read_reg24(I2C_HandleTypeDef *i2c, const uint16_t dev_addr, const uint8_t reg, uint32_t *value){
    
    uint8_t rx[3];

    if (HAL_I2C_Mem_Read(i2c, dev_addr, reg, I2C_MEMADD_SIZE_8BIT, rx, 3, I2C_16T_TIMEOUT) != HAL_OK) {
        return 1;
    }

    *value = ((uint32_t)rx[0] << 16) | ((uint32_t)rx[1] << 8) | ((uint32_t)rx[2]);
    return 0;
}
