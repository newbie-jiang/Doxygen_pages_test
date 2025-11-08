#ifndef BSP_AHT30_AHT30_DRIVER_PORTS_H_
#define BSP_AHT30_AHT30_DRIVER_PORTS_H_

#include <stddef.h>
#include <stdint.h>

#include "aht30_driver_config.h"

typedef enum
{
    AHT30_PORT_OK = 0,
    AHT30_PORT_ERROR_INVALID_PARAM = -1,
    AHT30_PORT_ERROR_TIMEOUT = -2,
    AHT30_PORT_ERROR_BUSY = -3,
    AHT30_PORT_ERROR_IO = -4
} aht30_port_status_t;

#ifdef __cplusplus
extern "C" {
#endif

#define AHT30_PORT_DEFAULT_TIMEOUT_MS (50U)

aht30_port_status_t aht30_port_i2c_write(uint8_t address,
                                         const uint8_t *data,
                                         size_t length,
                                         uint32_t timeout_ms);
aht30_port_status_t aht30_port_i2c_read(uint8_t address,
                                        uint8_t *data,
                                        size_t length,
                                        uint32_t timeout_ms);
void aht30_port_delay_ms(uint32_t delay_ms);
uint32_t aht30_port_get_tick_ms(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_AHT30_AHT30_DRIVER_PORTS_H_ */
