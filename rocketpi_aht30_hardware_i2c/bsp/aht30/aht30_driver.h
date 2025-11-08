/**
 * @file aht30_driver.h
 * @brief High-level driver for the AHT30 temperature and humidity sensor.
 */
#ifndef BSP_AHT30_AHT30_DRIVER_H_
#define BSP_AHT30_AHT30_DRIVER_H_

#include <stdbool.h>
#include <stdint.h>

#include "aht30_driver_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AHT30_I2C_ADDRESS (0x38U)

typedef enum
{
    AHT30_STATUS_OK = 0,
    AHT30_STATUS_INVALID_ARGUMENT = -1,
    AHT30_STATUS_NOT_INITIALIZED = -2,
    AHT30_STATUS_I2C_ERROR = -3,
    AHT30_STATUS_TIMEOUT = -4,
    AHT30_STATUS_SENSOR_BUSY = -5,
    AHT30_STATUS_DATA_ERROR = -6
} aht30_status_t;

typedef struct
{
    float temperature_c;
    float humidity_rh;
    uint8_t status_byte;
} aht30_measurement_t;

typedef struct
{
    bool is_initialized;
    bool is_calibrated;
    uint8_t address;
} aht30_context_t;

void aht30_driver_context_init(aht30_context_t *ctx);
aht30_status_t aht30_soft_reset(aht30_context_t *ctx);
aht30_status_t aht30_init(aht30_context_t *ctx);
aht30_status_t aht30_get_status(aht30_context_t *ctx, uint8_t *status_byte);
aht30_status_t aht30_read(aht30_context_t *ctx, aht30_measurement_t *measurement);
aht30_status_t aht30_recover(aht30_context_t *ctx);

#ifdef __cplusplus
}
#endif

#endif /* BSP_AHT30_AHT30_DRIVER_H_ */
