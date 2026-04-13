#include "mcp23008.h"
#include "utils.h"

HAL_StatusTypeDef MCP23008_Init(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_IOCON_t const *iocon){
    uint8_t buffer = 0x00; 

    buffer |= (iocon->seqop & 0x01) << 5; 
    buffer |= (iocon->disslw & 0x01) << 4; 
    buffer |= (iocon->haen & 0x01) << 3; 
    buffer |= (iocon->odr & 0x01) << 2; 
    buffer |= (iocon->intpol & 0x01) << 1; 
    uint8_t rc = i2c_write_reg8(hi2c, dev_addr, MCP23008_REG_IOCON, buffer);
    return (rc == 0) ? HAL_OK : HAL_ERROR;
}; 

HAL_StatusTypeDef MCP23008_SetPinDirection(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin, MCP23008_Dir_t dir){
    uint8_t iodir;
    if (i2c_read_reg8(hi2c, dev_addr, MCP23008_REG_IODIR, &iodir) != 0) return HAL_ERROR;

    if (dir == MCP23008_DIR_INPUT) {
        iodir |= (1U << pin);
    } else {
        iodir &= ~(1U << pin);
    }

    return (i2c_write_reg8(hi2c, dev_addr, MCP23008_REG_IODIR, iodir) == 0) ? HAL_OK : HAL_ERROR;
}

HAL_StatusTypeDef MCP23008_DigitalWrite(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin, MCP23008_Level_t level){
    uint8_t olat;
    /* Read current OLAT (output latch) */
    if (i2c_read_reg8(hi2c, dev_addr, MCP23008_REG_OLAT, &olat) != 0) return HAL_ERROR;

    if (level == MCP23008_LEVEL_HIGH) {
        olat |= (1U << pin);
    } else {
        olat &= ~(1U << pin);
    }

    return (i2c_write_reg8(hi2c, dev_addr, MCP23008_REG_OLAT, olat) == 0) ? HAL_OK : HAL_ERROR;
}

HAL_StatusTypeDef MCP23008_DigitalToggle(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin){
    uint8_t olat;
    if (i2c_read_reg8(hi2c, dev_addr, MCP23008_REG_OLAT, &olat) != 0) return HAL_ERROR;

    olat ^= (1U << pin);

    return (i2c_write_reg8(hi2c, dev_addr, MCP23008_REG_OLAT, olat) == 0) ? HAL_OK : HAL_ERROR;
}

HAL_StatusTypeDef MCP23008_DigitalRead(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin, MCP23008_Level_t *level){
    uint8_t gpio;
    if (i2c_read_reg8(hi2c, dev_addr, MCP23008_REG_GPIO, &gpio) != 0) return HAL_ERROR;

    *level = ( (gpio & (1U << pin)) != 0 ) ? MCP23008_LEVEL_HIGH : MCP23008_LEVEL_LOW;
    return HAL_OK;
}

HAL_StatusTypeDef MCP23008_SetPullUp(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, MCP23008_Pin_t pin, MCP23008_Pullup_t pu){
    uint8_t gppu;
    if (i2c_read_reg8(hi2c, dev_addr, MCP23008_REG_GPPU, &gppu) != 0) return HAL_ERROR;

    if (pu == MCP23008_PULLUP_ENABLE) {
        gppu |= (1U << pin);
    } else {
        gppu &= ~(1U << pin);
    }

    return (i2c_write_reg8(hi2c, dev_addr, MCP23008_REG_GPPU, gppu) == 0) ? HAL_OK : HAL_ERROR;
}

HAL_StatusTypeDef MCP23008_WriteGPIO(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, uint8_t gpio){
    return (i2c_write_reg8(hi2c, dev_addr, MCP23008_REG_OLAT, gpio) == 0) ? HAL_OK : HAL_ERROR;
}

HAL_StatusTypeDef MCP23008_ReadGPIO(I2C_HandleTypeDef *hi2c, uint8_t dev_addr, uint8_t *gpio){
    if (i2c_read_reg8(hi2c, dev_addr, MCP23008_REG_GPIO, gpio) != 0) return HAL_ERROR;
    return HAL_OK;
}
