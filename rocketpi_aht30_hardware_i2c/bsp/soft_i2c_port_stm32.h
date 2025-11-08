#ifndef BSP_SOFT_I2C_PORT_STM32_H_
#define BSP_SOFT_I2C_PORT_STM32_H_

#include <stdint.h>

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef SOFT_I2C_SCL_GPIO_CLK_ENABLE
#define SOFT_I2C_SCL_GPIO_CLK_ENABLE() __HAL_RCC_GPIOB_CLK_ENABLE()
#endif

#ifndef SOFT_I2C_SDA_GPIO_CLK_ENABLE
#define SOFT_I2C_SDA_GPIO_CLK_ENABLE() __HAL_RCC_GPIOB_CLK_ENABLE()
#endif

#ifndef SOFT_I2C_SCL_Pin
#define SOFT_I2C_SCL_Pin AHT30_SCL_Pin
#endif

#ifndef SOFT_I2C_SCL_GPIO_Port
#define SOFT_I2C_SCL_GPIO_Port AHT30_SCL_GPIO_Port
#endif

#ifndef SOFT_I2C_SDA_Pin
#define SOFT_I2C_SDA_Pin AHT30_SDA_Pin
#endif

#ifndef SOFT_I2C_SDA_GPIO_Port
#define SOFT_I2C_SDA_GPIO_Port AHT30_SDA_GPIO_Port
#endif

typedef void (*soft_i2c_clk_enable_cb_t)(void);

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
    soft_i2c_clk_enable_cb_t clk_enable;
} soft_i2c_port_pin_t;

typedef struct
{
    soft_i2c_port_pin_t scl;
    soft_i2c_port_pin_t sda;
} soft_i2c_port_gpio_bus_t;

#ifdef __cplusplus
}
#endif

#endif /* BSP_SOFT_I2C_PORT_STM32_H_ */
