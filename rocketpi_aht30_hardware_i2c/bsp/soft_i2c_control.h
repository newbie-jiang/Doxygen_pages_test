#ifndef BSP_SOFT_I2C_CONTROL_H_
#define BSP_SOFT_I2C_CONTROL_H_

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "soft_i2c_control_ports.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint32_t half_period_us;
    const soft_i2c_port_t *port;
} soft_i2c_control_config_t;

typedef struct
{
    soft_i2c_control_config_t config;
    bool is_initialized;
} soft_i2c_control_handle_t;

void soft_i2c_control_init(soft_i2c_control_handle_t *handle,
                           const soft_i2c_control_config_t *config);
int32_t soft_i2c_control_write(soft_i2c_control_handle_t *handle,
                               uint8_t address,
                               const uint8_t *data,
                               size_t length);
int32_t soft_i2c_control_read(soft_i2c_control_handle_t *handle,
                              uint8_t address,
                              uint8_t *data,
                              size_t length);

#ifdef __cplusplus
}
#endif

#endif /* BSP_SOFT_I2C_CONTROL_H_ */
