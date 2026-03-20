/**
 * @file tmp116_naidrv.h
 * @brief Driver for the TMP116 temperature sensor (I2C interface)
 * @author Pascal Moll
 * @date 2026-03-20
 *
 * @details
 * Provides basic functionality to configure and read data from the TMP116 sensor.
 */

#ifndef TMP116_NAIDRV_H 
#define TMP116_NAIDRV_H
#include "main.h"
#include <stdint.h>

// Register definitions 
#define TMP116_NAIDRV_TEMP 0x00
#define TMP116_NAIDRV_CFGR 0x01
#define TMP116_NAIDRV_HIGH_LIM 0x03
#define TMP116_NAIDRV_LOW_LIM 0x03
#define TMP116_NAIDRV_DEVICE_ID 0x0F

// struct definitions 

/**
 * @brief Configuration structure for TMP116 sensor
 */
typedef struct {
    uint8_t high_alert_flag; 
    uint8_t low_alert_flag; 
    uint8_t data_ready_flag; 
    uint8_t eeprom_busy; 
    uint8_t conversion_mode; 
    uint8_t conversion_averaging_mode; 
    uint8_t thermal_alert; 
    uint8_t alert_polarity_bit; 
    uint8_t alert_select_bit;
    uint8_t dev_addr;  
} tmp116_naidrv_cfgr_t; 

/**
 * @brief Reads the device ID register
 *
 * @param i2c_handle Pointer to I2C handle
 * @param who_am_i Pointer to variable where the device ID will be stored
 *
 * @retval 0 Success
 * @retval 1 Failure
 */
uint8_t tmp116_naidrv_who_am_i(I2C_HandleTypeDef *i2c_handle, uint16_t *who_am_i); 

/**
 * @brief Configures the TMP116 sensor
 *
 * @param i2c_handle Pointer to I2C handle
 * @param conf Pointer to configuration structure
 *
 * @retval 0 Success
 * @retval 1 Failure
 */
uint8_t tmp116_naidrv_configure(I2C_HandleTypeDef *i2c_handle, tmp116_naidrv_cfgr_t *conf); 

/**
 * @brief Reads the current temperature from the sensor
 *
 * @param i2c_handle Pointer to I2C handle
 * @param temperature Pointer to variable where temperature will be stored (in °C)
 *
 * @retval 0 Success
 * @retval 1 Failure
 */
uint8_t tmp116_naidrv_read_temp(I2C_HandleTypeDef *i2c_handle, float *temperature); 

#endif //TPM116_NAIDRV