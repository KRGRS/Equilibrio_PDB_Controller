/**
 * @file mcp23008.h
 * @brief MCP23008 register names, enums and function prototypes
 *        Coherent names follow Microchip MCP23008 datasheet terminology.
 */

#ifndef MCP23008_H
#define MCP23008_H

#include <stdint.h>
#include "stm32l4xx_hal.h"

// I2C 7-bit base address for MCP23008 (A2..A0 = 0)
#define MCP23008_ADDR_BASE           0x20U

// MCP23008 register addresses (datasheet names)
#define MCP23008_REG_IODIR           0x00U
#define MCP23008_REG_IPOL            0x01U
#define MCP23008_REG_GPINTEN         0x02U
#define MCP23008_REG_DEFVAL          0x03U
#define MCP23008_REG_INTCON          0x04U
#define MCP23008_REG_IOCON           0x05U
#define MCP23008_REG_GPPU            0x06U
#define MCP23008_REG_INTF            0x07U
#define MCP23008_REG_INTCAP          0x08U // read only
#define MCP23008_REG_GPIO            0x09U
#define MCP23008_REG_OLAT            0x0AU

// GPIO pin identifiers
typedef enum {
    MCP23008_PIN_0 = 0U,
    MCP23008_PIN_1,
    MCP23008_PIN_2,
    MCP23008_PIN_3,
    MCP23008_PIN_4,
    MCP23008_PIN_5,
    MCP23008_PIN_6,
    MCP23008_PIN_7
} MCP23008_Pin_t;

// Pin direction
typedef enum {
    MCP23008_DIR_OUTPUT = 0U,
    MCP23008_DIR_INPUT  = 1U
} MCP23008_Dir_t;

// Input polarity
typedef enum {
    MCP23008_POLARITY_NORMAL  = 0U, // same 
    MCP23008_POLARITY_INVERT  = 1U  // reflect
} MCP23008_Polarity_t;

// Pull-up
typedef enum {
    MCP23008_PULLUP_DISABLE = 0U,
    MCP23008_PULLUP_ENABLE  = 1U
} MCP23008_Pullup_t;

// Logic level
typedef enum {
    MCP23008_LEVEL_LOW  = 0U,
    MCP23008_LEVEL_HIGH = 1U
} MCP23008_Level_t;

// IOCON configuration bit-fields (user-friendly)
typedef struct {
    uint8_t seqop;   // Sequential operation mode (SEQOP)
    uint8_t disslw;  // Slew rate control disable (DISSLW)
    uint8_t haen;    // Hardware addressing enable (HAEN)
    uint8_t odr;     // Open-drain output (ODR)
    uint8_t intpol;  // Interrupt polarity (INTPOL)
} MCP23008_IOCON_t;

/**
 * @brief 
 * 
 * @param hi2c 
 * @param dev_addr 
 * @param iocon 
 * @return HAL_StatusTypeDef 
 */
HAL_StatusTypeDef MCP23008_Init(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_IOCON_t const *iocon);

/**
 * @brief 
 * 
 * @param hi2c 
 * @param dev_addr 
 * @param pin 
 * @param dir 
 * @return HAL_StatusTypeDef 
 */
HAL_StatusTypeDef MCP23008_SetPinDirection(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin, MCP23008_Dir_t dir);

/**
 * @brief 
 * 
 * @param hi2c 
 * @param dev_addr 
 * @param pin 
 * @param level 
 * @return HAL_StatusTypeDef 
 */
HAL_StatusTypeDef MCP23008_DigitalWrite(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin, MCP23008_Level_t level);

/**
 * @brief 
 * 
 * @param hi2c 
 * @param dev_addr 
 * @param pin 
 * @return HAL_StatusTypeDef 
 */
HAL_StatusTypeDef MCP23008_DigitalToggle(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin);

/**
 * @brief 
 * 
 * @param hi2c 
 * @param dev_addr 
 * @param pin 
 * @param level 
 * @return HAL_StatusTypeDef 
 */
HAL_StatusTypeDef MCP23008_DigitalRead(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin, MCP23008_Level_t *level);

/**
 * @brief 
 * 
 * @param hi2c 
 * @param dev_addr 
 * @param pin 
 * @param pu 
 * @return HAL_StatusTypeDef 
 */
HAL_StatusTypeDef MCP23008_SetPullUp(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin, MCP23008_Pullup_t pu);

/**
 * @brief 
 * 
 * @param hi2c 
 * @param dev_addr 
 * @param gpio 
 * @return HAL_StatusTypeDef 
 */
HAL_StatusTypeDef MCP23008_WriteGPIO(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, uint8_t gpio);

/**
 * @brief 
 * 
 * @param hi2c 
 * @param dev_addr 
 * @param gpio 
 * @return HAL_StatusTypeDef 
 */
HAL_StatusTypeDef MCP23008_ReadGPIO(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, uint8_t *gpio);

#endif /* MCP23008_H */