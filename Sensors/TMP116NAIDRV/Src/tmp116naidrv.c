#include "tmp116naidrv.h"
#include "stm32l4xx_hal_def.h"
#include "stm32l4xx_hal_i2c.h"
#include <stdint.h>

uint8_t tmp116_naidrv_who_am_i(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, uint16_t *who_am_i){
    
    uint8_t reg = TMP116_NAIDRV_DEVICE_ID;
    uint8_t rx[2];

    if (HAL_I2C_Master_Transmit(i2c_handle, dev_addr, &reg, 1, TMP116_I2C_TIMEOUT_MS) != HAL_OK) {
        return 1;
    }

    if (HAL_I2C_Master_Receive(i2c_handle, dev_addr, rx, 2, TMP116_I2C_TIMEOUT_MS) != HAL_OK) {
        return 1;
    }

    *who_am_i = ((uint16_t)rx[0] << 8) | rx[1];

    return 0; 
}; 

uint8_t tmp116_naidrv_configure(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, tmp116_naidrv_cfgr_t *conf){

    // set config register 
    uint16_t buffer = 0x0000; 

    buffer |= (conf->conversion_mode & 0x03) << 10;
    buffer |= (conf->conversion_cycle_bit & 0x01) << 7;
    buffer |= (conf->conversion_averaging_mode & 0x03) << 5;
    buffer |= (conf->thermal_alert & 0x01) << 4;
    buffer |= (conf->alert_polarity_bit & 0x01) << 3;
    buffer |= (conf->alert_select_bit & 0x01) << 2;

    uint8_t payload[3]; 
    
    payload[0] = TMP116_NAIDRV_CFGR; 
    payload[1] = (buffer >> 8) & 0xFF; 
    payload[2] = buffer & 0xFF; 
    
    if(HAL_I2C_Master_Transmit(i2c_handle, dev_addr, payload, 3, TMP116_I2C_TIMEOUT_MS) != HAL_OK){
        return 1; 
    }

    // set the high limit 
    payload[0] = TMP116_NAIDRV_HIGH_LIM; 
    payload[1] = (conf->high_limit >> 8) & 0xFF; 
    payload[2] = conf->high_limit & 0xFF; 

    if(HAL_I2C_Master_Transmit(i2c_handle, dev_addr, payload, 3, TMP116_I2C_TIMEOUT_MS) != HAL_OK){
        return 1; 
    }

    // set the low limit 
    payload[0] = TMP116_NAIDRV_LOW_LIM; 
    payload[1] = (conf->low_limit >> 8) & 0xFF; 
    payload[2] = conf->low_limit & 0xFF; 

    if(HAL_I2C_Master_Transmit(i2c_handle, dev_addr, payload, 3, TMP116_I2C_TIMEOUT_MS) != HAL_OK){
        return 1; 
    }

    return 0; 
}; 

uint8_t tmp116_naidrv_read_temp(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, float *temperature){

    uint8_t reg = TMP116_NAIDRV_TEMP; 
    uint8_t rx[2]; 

    if(HAL_I2C_Master_Transmit(i2c_handle, dev_addr, (uint8_t *) &reg, 1, TMP116_I2C_TIMEOUT_MS) != HAL_OK){
        return 1; 
    }

    if(HAL_I2C_Master_Receive(i2c_handle, dev_addr, (uint8_t *) rx, 2, TMP116_I2C_TIMEOUT_MS) != HAL_OK){
        return 1; 
    }

    int16_t tmp_raw = ((int16_t)rx[0] << 8) | rx[1];
    *temperature = (float) tmp_raw * TMP116_CONSTANT; 

    return 0; 
}; 

uint8_t tmp116_naidrv_read_config(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, uint16_t *conf){

    uint8_t reg = TMP116_NAIDRV_CFGR; 
    uint8_t rx[2]; 

    if (HAL_I2C_Master_Transmit(i2c_handle, dev_addr, &reg, 1, TMP116_I2C_TIMEOUT_MS) != HAL_OK) {
        return 1;
    }

    if (HAL_I2C_Master_Receive(i2c_handle, dev_addr, rx, 2, TMP116_I2C_TIMEOUT_MS) != HAL_OK) {
        return 1;
    }

    *conf = ((uint16_t)rx[0] << 8) | rx[1];

    return 0; 
}