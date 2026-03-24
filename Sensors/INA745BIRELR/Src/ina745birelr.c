#include "ina745birelr.h"
#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_i2c.h"
#include "utils.h"
#include "debug_log.h"

uint8_t ina745birelr_who_am_i(I2C_HandleTypeDef *i2c, uint8_t dev_addr, uint16_t *who_am_i){

    if(i2c_read_reg16(i2c, dev_addr, INA745BIRELR_MANUFACTURER_ID, who_am_i) != 0){
        LOG_ERROR("I2C call to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }; 

    return 0; 
}; 

uint8_t ina745birelr_config(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, const ina745birelr_cfg_t *cfg){
    // set gen config register 
    uint16_t buffer = 0x0000; 

    // no reset as the power up will be a reset
    buffer |= (cfg->conf.convdly & 0xFF) << 6; 

    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_CONFIG, buffer) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }; 

    // config of the adc config 
    buffer = 0x0000; 

    buffer |= (cfg->adc_conf.mode & 0xF) << 12; 
    buffer |= (cfg->adc_conf.vbusct & 0x7) << 9; 
    buffer |= (cfg->adc_conf.vsenct & 0x7) << 6; 
    buffer |= (cfg->adc_conf.tct & 0x7) << 3; 
    buffer |= (cfg->adc_conf.avg & 0x7); 

    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_ADC_CONFIG, buffer) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }

    // configures the alert register; 
    buffer = 0x0000; 

    buffer |= (cfg->alert_conf.alatch & 0x01) << 15; 
    buffer |= (cfg->alert_conf.cnvr & 0x01) << 14; 
    buffer |= (cfg->alert_conf.slowalert & 0x01) << 13; 
    buffer |= (cfg->alert_conf.apol & 0x01) << 12;

    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_DIAG_ALRT, buffer) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }

    // configures the limits
    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_COL, cfg->col) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }
    
    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_CUL, cfg->cul) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }
    
    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_BOVL, cfg->bovl & 0x7FFF) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }
    
    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_BUVL, cfg->buvl & 0x7FFF) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }
    
    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_TEMP_LIMIT, cfg->temp_limit & 0x07FF) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }
    
    if(i2c_write_reg16(i2c, dev_addr, INA745BIRELR_PWR_LIMIT, cfg->pwr_limit) != 0){
        LOG_ERROR("I2C write to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }

    return 0;
}; 

uint8_t ina745birelr_read_bus_voltage(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, float *busvoltage){
    
    uint16_t rx; 

    if(i2c_read_reg16(i2c, dev_addr, INA745BIRELR_VBUS, &rx) != 0){
        LOG_ERROR("I2C call to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }

    *busvoltage = ((float) rx) * INA745BIRELR_VBUS_CONV_FACTOR;  

    return 0; 
}; 

uint8_t ina745birelr_read_current(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, float *current){

    uint16_t rx; 

    if(i2c_read_reg16(i2c, dev_addr, INA745BIRELR_CURRENT, &rx) != 0){
        LOG_ERROR("I2C call to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }

    *current = ((float) rx) * INA745BIRELR_CURRENT_CONV_FACTOR;  

    return 0; 
}; 

uint8_t ina745birelr_read_power(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, float *power){

    uint32_t rx; 

    if(i2c_read_reg24(i2c, dev_addr, INA745BIRELR_VBUS, &rx) != 0){
        LOG_ERROR("I2C call to Power Monitor 0x%02X failed", dev_addr);
        return 1; 
    }

    *power = ((float) rx) * INA745BIRELR_POWER_CONV_FACTOR;  

    return 0; 
}; 