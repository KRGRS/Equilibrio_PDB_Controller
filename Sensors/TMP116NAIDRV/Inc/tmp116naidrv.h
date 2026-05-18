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

#include <stdint.h>
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_i2c.h"

// Register definitions 
#define TMP116_NAIDRV_TEMP 0x00
#define TMP116_NAIDRV_CFGR 0x01
#define TMP116_NAIDRV_HIGH_LIM 0x02
#define TMP116_NAIDRV_LOW_LIM 0x03
#define TMP116_NAIDRV_DEVICE_ID 0x0F

#define TMP116_NAIDRV_DEVICE_ID_VALUE ((uint16_t)0x1116U)

// user defines
#define TMP116_I2C_TIMEOUT_MS 20U 
#define TMP116_CONSTANT 0.0078125f

// mask macros for flag checking 
#define TMP116_HIGH_ALERT_BIT   (1U << 15)
#define TMP116_LOW_ALERT_BIT    (1U << 14)
#define TMP116_DATA_READY_BIT   (1U << 13)

/**
 * @brief Configuration structure for TMP116 sensor
 */
typedef struct {
    uint8_t conversion_mode; 
    uint8_t conversion_cycle_bit; 
    uint8_t conversion_averaging_mode; 
    uint8_t thermal_alert; 
    uint8_t alert_polarity_bit; 
    uint8_t alert_select_bit;
    uint16_t high_limit; 
    uint16_t low_limit; 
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
uint8_t tmp116_naidrv_who_am_i(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, uint16_t *who_am_i); 

/**
 * @brief Configures the TMP116 sensor
 *
 * @param i2c_handle Pointer to I2C handle
 * @param conf Pointer to configuration structure
 *
 * @retval 0 Success
 * @retval 1 Failure
 */
uint8_t tmp116_naidrv_configure(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, tmp116_naidrv_cfgr_t *conf); 

/**
 * @brief Reads the current temperature from the sensor
 *
 * @param i2c_handle Pointer to I2C handle
 * @param temperature Pointer to variable where temperature will be stored (in °C)
 *
 * @retval 0 Success
 * @retval 1 Failure
 */
uint8_t tmp116_naidrv_read_temp(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, float *temperature); 

/**
 * @brief Reads the config register for checking the error / data ready flags 
 * 
 * @param i2c_handle Pointer to I2C handle 
 * @param dev_addr Device address 7-bit
 * @param conf pointer to variable where config will be stored 
 * @return uint8_t 
 */
uint8_t tmp116_naidrv_read_config(I2C_HandleTypeDef *i2c_handle, uint8_t dev_addr, uint16_t *conf); 

#endif //TPM116_NAIDRV
