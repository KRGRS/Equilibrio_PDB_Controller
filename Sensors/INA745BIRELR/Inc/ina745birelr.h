/**
 * @file ina745birelr.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-03-21
 * 
 * @copyright Copyright (c) 2026
 * 
 */
 #ifndef INA745BIRELR_H
 #define INA745BIRELR_H

#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_i2c.h"
#include <stdint.h>

 #define INA745BIRELR_CONFIG 0x00 // configuration
 #define INA745BIRELR_ADC_CONFIG 0x01 // ADC configuration
 #define INA745BIRELR_VBUS 0x05 // Bus voltage measurement 
 #define INA745BIRELR_DIETEMP 0x06 // temperature measurement 
 #define INA745BIRELR_CURRENT 0x07 // current result 
 #define INA745BIRELR_POWER 0x08 // power result 
 #define INA745BIRELR_ENERGY 0x09 // energy result 
 #define INA745BIRELR_CHARGE 0x0A // charge result 
 #define INA745BIRELR_DIAG_ALRT 0x0B // diagnostic flags and alert 
 #define INA745BIRELR_COL 0x0C // current over-limit threshold 
 #define INA745BIRELR_CUL 0x0D // current under-limit threshold 
 #define INA745BIRELR_BOVL 0x0E // bus overvoltage threshold 
 #define INA745BIRELR_BUVL 0x0F // bus undervoltage threshold 
 #define INA745BIRELR_TEMP_LIMIT 0x10 // temperature over-limit threshold 
 #define INA745BIRELR_PWR_LIMIT 0x11 // power over-limit threshold 
 #define INA745BIRELR_MANUFACTURER_ID 0x3E // manufacturer ID 

 #define INA745BIRELR_ENERGYOF_MASK (1U << 11)
 #define INA745BIRELR_CHARGEOF_MASK (1U << 10)
 #define INA745BIRELR_MATHOF_MASK (1U << 9)
 #define INA745BIRELR_TMPOL_MASK (1U << 7)
 #define INA745BIRELR_CURRENTTOL_MASK (1U << 6)
 #define INA745BIRELR_CURRENTUL_MASK (1U << 5)
 #define INA745BIRELR_BUSOL_MASK (1U << 4)
 #define INA745BIRELR_BUSUL_MASK (1U << 3)
 #define INA745BIRELR_POL_MASK (1U << 2)
 #define INA745BIRELR_CNVRF_MASK (1U << 1)
 #define INA745BIRELR_MEMSTAT_MASK (1U)

#define INA745BIRELR_TIMEOUT_MS 20
#define INA745BIRELR_VBUS_CONV_FACTOR 0.003125f
#define INA745BIRELR_CURRENT_CONV_FACTOR 0.0012f
#define INA745BIRELR_POWER_CONV_FACTOR  0.00024f

#define INA745BIRELR_MANUFACTURER_ID_VALUE 0x5449 // ASCII TI

typedef struct {
    uint8_t rst; // reset bit setting to 1 generates system reset (clears automatically)
    uint8_t rstacc; // resets the contenets of accumulation registers ENERGY and CHARGE to 0
    uint8_t convdly; // sets the delay for inital ADC conversion in steps of 2ms  
} ina745birelr_gen_config_t; 

typedef struct {
    uint8_t mode; 
    uint8_t vbusct; // conversion time of the bus voltage measurement 
    uint8_t vsenct; // conversion time of the shunt resistor voltage 
    uint8_t tct; // converstion time of the temperature measurement 
    uint8_t avg; // selects ADC sample averaging count; 
} ina745birelr_adc_config_t; 

typedef struct {
    uint8_t alatch; // alert latch bit 
    uint8_t cnvr; // conversion ready set pin; 
    uint8_t slowalert; // alert is asserted when the average value completed 
    uint8_t apol; // alert polarity bit; 
} ina745birelr_diag_alert_t; 

typedef struct {
    ina745birelr_gen_config_t conf; 
    ina745birelr_adc_config_t adc_conf; 
    ina745birelr_diag_alert_t alert_conf; 
    uint16_t col; 
    uint16_t cul; 
    uint16_t bovl; 
    uint16_t buvl; 
    uint16_t temp_limit; 
    uint16_t pwr_limit; 
} ina745birelr_cfg_t; 


/**
 * @brief 
 * 
 * @param i2c 
 * @param dev_addr 
 * @param who_am_i 
 * @return uint8_t 
 */
uint8_t ina745birelr_who_am_i(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, uint16_t *who_am_i); 

/**
 * @brief 
 * 
 * @param i2c 
 * @param dev_addr 
 * @param cfg 
 * @return uint8_t 
 */
uint8_t ina745birelr_config(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, const ina745birelr_cfg_t *cfg);

/**
 * @brief 
 * 
 * @param i2c 
 * @param dev_addr 
 * @param busvoltage 
 * @return uint8_t 
 */
uint8_t ina745birelr_read_bus_voltage(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, float *busvoltage); 

/**
 * @brief 
 * 
 * @param i2c 
 * @param dev_addr 
 * @param current 
 * @return uint8_t 
 */
uint8_t ina745birelr_read_current(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, float *current); 

/**
 * @brief 
 * 
 * @param i2c 
 * @param dev_addr 
 * @param power 
 * @return uint8_t 
 */
uint8_t ina745birelr_read_power(I2C_HandleTypeDef *i2c, const uint8_t dev_addr, float *power); 

 #endif // INA745BIRELR_H
