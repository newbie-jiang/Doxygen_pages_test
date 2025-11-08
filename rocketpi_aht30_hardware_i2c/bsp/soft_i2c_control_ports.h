#ifndef BSP_SOFT_I2C_CONTROL_PORTS_H_
#define BSP_SOFT_I2C_CONTROL_PORTS_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct soft_i2c_port_ops
{
    void (*init)(void *context);
    void (*scl_high)(void *context);
    void (*scl_low)(void *context);
    void (*sda_high)(void *context);
    void (*sda_low)(void *context);
    uint8_t (*read_scl)(void *context);
    uint8_t (*read_sda)(void *context);
    void (*delay_us)(void *context, uint32_t delay_us);
} soft_i2c_port_ops_t;

typedef struct
{
    void *context;
    const soft_i2c_port_ops_t *ops;
} soft_i2c_port_t;

const soft_i2c_port_t *soft_i2c_port_get_default(void);
void soft_i2c_port_init(const soft_i2c_port_t *port);
void soft_i2c_port_scl_high(const soft_i2c_port_t *port);
void soft_i2c_port_scl_low(const soft_i2c_port_t *port);
void soft_i2c_port_sda_high(const soft_i2c_port_t *port);
void soft_i2c_port_sda_low(const soft_i2c_port_t *port);
uint8_t soft_i2c_port_read_scl(const soft_i2c_port_t *port);
uint8_t soft_i2c_port_read_sda(const soft_i2c_port_t *port);
void soft_i2c_port_delay_us(const soft_i2c_port_t *port, uint32_t delay_us);

#ifndef SOFT_I2C_PORT_PLATFORM_HEADER
#define SOFT_I2C_PORT_PLATFORM_HEADER "soft_i2c_port_stm32.h"
#endif
#include SOFT_I2C_PORT_PLATFORM_HEADER

#ifdef __cplusplus
}
#endif

#endif /* BSP_SOFT_I2C_CONTROL_PORTS_H_ */
