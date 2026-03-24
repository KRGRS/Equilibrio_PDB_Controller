#include "tmp116naidrv.h"
#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_def.h"
#include "stm32l4xx_hal_i2c.h"
#include <stdint.h>
#include "debug_log.h"
#include "utils.h"

uint8_t tmp116_naidrv_who_am_i(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, uint16_t *who_am_i){
    
    if (i2c_read_reg16(i2c_handle, dev_addr, TMP116_NAIDRV_DEVICE_ID, who_am_i) != 0){
        LOG_ERROR("I2C call to temp sensor 0x%02X failed", dev_addr);
        return 1;  
    }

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

    if(i2c_write_reg16(i2c_handle, dev_addr, TMP116_NAIDRV_CFGR, buffer) != 0){
        LOG_ERROR("I2C write to temp sensor 0x%02X failed", dev_addr);
        return 1; 
    }

    if(i2c_write_reg16(i2c_handle, dev_addr, TMP116_NAIDRV_HIGH_LIM, conf->high_limit) != 0){
        LOG_ERROR("I2C write to temp sensor 0x%02X failed", dev_addr);
        return 1; 
    }

    if(i2c_write_reg16(i2c_handle, dev_addr, TMP116_NAIDRV_LOW_LIM, conf->low_limit) != 0){
        LOG_ERROR("I2C write to temp sensor 0x%02X failed", dev_addr);
        return 1; 
    }

    return 0; 
}; 

uint8_t tmp116_naidrv_read_temp(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, float *temperature){

    uint16_t temp_raw; 

    if(i2c_read_reg16(i2c_handle, dev_addr, TMP116_NAIDRV_TEMP, &temp_raw) != 0){
        LOG_ERROR("I2C call to temp sensor 0x%02X failed", dev_addr);
        return 1; 
    }

    *temperature = (float) temp_raw * TMP116_CONSTANT; 

    return 0; 
}; 

uint8_t tmp116_naidrv_read_config(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, uint16_t *conf){

    if(i2c_read_reg16(i2c_handle, dev_addr, TMP116_NAIDRV_CFGR, conf) != 0){
        LOG_ERROR("I2C call to temp sensor 0x%02X failed", dev_addr);
        return 1; 
    }

    return 0; 
}