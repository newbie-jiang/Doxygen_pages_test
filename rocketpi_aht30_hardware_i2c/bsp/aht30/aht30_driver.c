#include "aht30_driver.h"

#include <stddef.h>
#include <string.h>

#include "aht30_driver_ports.h"

#define AHT30_CMD_TRIGGER_MEASUREMENT 0xACU
#define AHT30_CMD_SOFT_RESET          0xBAU
#define AHT30_CMD_CALIBRATE           0xBEU
#define AHT30_CMD_STATUS_READ         0x71U

#define AHT30_STATUS_BUSY_MASK        0x80U
#define AHT30_STATUS_CALIB_MASK       0x08U

#define AHT30_COMMAND_DELAY_MS        10U
#define AHT30_AFTER_RESET_DELAY_MS    20U
#define AHT30_MAX_MEASUREMENT_MS      (AHT30_DRIVER_MEASUREMENT_TIMEOUT_MS)
#define AHT30_STATUS_POLL_DELAY_MS    (AHT30_DRIVER_STATUS_POLL_DELAY_MS)
#define AHT30_DATA_FRAME_SIZE         6U
#if AHT30_DRIVER_ENABLE_CRC_CHECK
#define AHT30_DATA_TOTAL_SIZE         (AHT30_DATA_FRAME_SIZE + 1U)
#else
#define AHT30_DATA_TOTAL_SIZE         (AHT30_DATA_FRAME_SIZE)
#endif

static aht30_status_t aht30_write_command(aht30_context_t *ctx,
                                          const uint8_t *cmd,
                                          size_t length,
                                          uint32_t post_delay_ms);
static aht30_status_t aht30_wait_ready(aht30_context_t *ctx, uint32_t timeout_ms);
static void aht30_normalize_measurement(aht30_measurement_t *measurement);
static aht30_status_t aht30_status_from_port(aht30_port_status_t port_status);
#if AHT30_DRIVER_ENABLE_CRC_CHECK
static uint8_t aht30_crc8(const uint8_t *data, size_t length);
#endif

void aht30_driver_context_init(aht30_context_t *ctx)
{
    if (ctx == NULL)
    {
        return;
    }

    memset(ctx, 0, sizeof(*ctx));
    ctx->address = AHT30_I2C_ADDRESS;
}

aht30_status_t aht30_soft_reset(aht30_context_t *ctx)
{
    if (ctx == NULL)
    {
        return AHT30_STATUS_INVALID_ARGUMENT;
    }

    uint8_t cmd = AHT30_CMD_SOFT_RESET;
    aht30_status_t status = aht30_write_command(ctx, &cmd, 1U, AHT30_AFTER_RESET_DELAY_MS);
    if (status == AHT30_STATUS_OK)
    {
        ctx->is_initialized = false;
        ctx->is_calibrated = false;
    }
    return status;
}

aht30_status_t aht30_init(aht30_context_t *ctx)
{
    if (ctx == NULL)
    {
        return AHT30_STATUS_INVALID_ARGUMENT;
    }

    aht30_status_t status = aht30_soft_reset(ctx);
    if (status != AHT30_STATUS_OK)
    {
        return status;
    }

    const uint8_t init_cmd[] = {AHT30_CMD_CALIBRATE, 0x08U, 0x00U};
    status = aht30_write_command(ctx, init_cmd, sizeof(init_cmd), AHT30_COMMAND_DELAY_MS);
    if (status != AHT30_STATUS_OK)
    {
        return status;
    }

    status = aht30_wait_ready(ctx, AHT30_MAX_MEASUREMENT_MS);
    if (status != AHT30_STATUS_OK)
    {
        return status;
    }

    uint8_t status_byte = 0U;
    status = aht30_get_status(ctx, &status_byte);
    if (status != AHT30_STATUS_OK)
    {
        return status;
    }

    if ((status_byte & AHT30_STATUS_CALIB_MASK) == 0U)
    {
        return AHT30_STATUS_DATA_ERROR;
    }

    ctx->is_initialized = true;
    ctx->is_calibrated = true;
    return AHT30_STATUS_OK;
}

aht30_status_t aht30_get_status(aht30_context_t *ctx, uint8_t *status_byte)
{
    if ((ctx == NULL) || (status_byte == NULL))
    {
        return AHT30_STATUS_INVALID_ARGUMENT;
    }

    const aht30_port_status_t port_status =
        aht30_port_i2c_read(ctx->address,
                            status_byte,
                            1U,
                            AHT30_PORT_DEFAULT_TIMEOUT_MS);
    if (port_status != AHT30_PORT_OK)
    {
        return aht30_status_from_port(port_status);
    }

    return AHT30_STATUS_OK;
}

aht30_status_t aht30_read(aht30_context_t *ctx, aht30_measurement_t *measurement)
{
    if ((ctx == NULL) || (measurement == NULL))
    {
        return AHT30_STATUS_INVALID_ARGUMENT;
    }

    if (ctx->is_initialized == false)
    {
        return AHT30_STATUS_NOT_INITIALIZED;
    }

    if (ctx->is_calibrated == false)
    {
        return AHT30_STATUS_DATA_ERROR;
    }

    const uint8_t trigger_cmd[] = {AHT30_CMD_TRIGGER_MEASUREMENT, 0x33U, 0x00U};
    aht30_status_t status = aht30_write_command(ctx, trigger_cmd, sizeof(trigger_cmd), 0U);
    if (status != AHT30_STATUS_OK)
    {
        return status;
    }

    status = aht30_wait_ready(ctx, AHT30_MAX_MEASUREMENT_MS);
    if (status != AHT30_STATUS_OK)
    {
        return status;
    }

    uint8_t raw_data[AHT30_DATA_TOTAL_SIZE] = {0};
    aht30_port_status_t port_status =
        aht30_port_i2c_read(ctx->address, raw_data, sizeof(raw_data), AHT30_PORT_DEFAULT_TIMEOUT_MS);
    if (port_status != AHT30_PORT_OK)
    {
        return aht30_status_from_port(port_status);
    }

#if AHT30_DRIVER_ENABLE_CRC_CHECK
    if (aht30_crc8(raw_data, AHT30_DATA_FRAME_SIZE) != raw_data[AHT30_DATA_FRAME_SIZE])
    {
        return AHT30_STATUS_DATA_ERROR;
    }
#endif

    const uint8_t status_byte = raw_data[0];
    if ((status_byte & AHT30_STATUS_BUSY_MASK) != 0U)
    {
        return AHT30_STATUS_SENSOR_BUSY;
    }

    const uint32_t humidity_raw = ((uint32_t)raw_data[1] << 12) |
                                  ((uint32_t)raw_data[2] << 4) |
                                  ((uint32_t)(raw_data[3] >> 4) & 0x0FU);
    const uint32_t temperature_raw = (((uint32_t)raw_data[3] & 0x0FU) << 16) |
                                     ((uint32_t)raw_data[4] << 8) |
                                     ((uint32_t)raw_data[5]);

    measurement->humidity_rh = ((float)humidity_raw * 100.0f) / 1048576.0f;
    measurement->temperature_c = ((float)temperature_raw * 200.0f) / 1048576.0f - 50.0f;
    measurement->status_byte = status_byte;
    aht30_normalize_measurement(measurement);
    return AHT30_STATUS_OK;
}

aht30_status_t aht30_recover(aht30_context_t *ctx)
{
    return aht30_init(ctx);
}

static aht30_status_t aht30_write_command(aht30_context_t *ctx,
                                          const uint8_t *cmd,
                                          size_t length,
                                          uint32_t post_delay_ms)
{
    if ((ctx == NULL) || (cmd == NULL) || (length == 0U))
    {
        return AHT30_STATUS_INVALID_ARGUMENT;
    }

    const aht30_port_status_t port_status =
        aht30_port_i2c_write(ctx->address, cmd, length, AHT30_PORT_DEFAULT_TIMEOUT_MS);
    if (port_status != AHT30_PORT_OK)
    {
        return aht30_status_from_port(port_status);
    }

    if (post_delay_ms > 0U)
    {
        aht30_port_delay_ms(post_delay_ms);
    }

    return AHT30_STATUS_OK;
}

static aht30_status_t aht30_wait_ready(aht30_context_t *ctx, uint32_t timeout_ms)
{
    if (ctx == NULL)
    {
        return AHT30_STATUS_INVALID_ARGUMENT;
    }

    const uint32_t start = aht30_port_get_tick_ms();
    while ((uint32_t)(aht30_port_get_tick_ms() - start) <= timeout_ms)
    {
        uint8_t status_byte = 0U;
        aht30_status_t status = aht30_get_status(ctx, &status_byte);
        if (status == AHT30_STATUS_OK)
        {
            if ((status_byte & AHT30_STATUS_BUSY_MASK) == 0U)
            {
                return AHT30_STATUS_OK;
            }
        }
        else if (status != AHT30_STATUS_I2C_ERROR)
        {
            return status;
        }

        aht30_port_delay_ms(AHT30_STATUS_POLL_DELAY_MS);
    }

    return AHT30_STATUS_TIMEOUT;
}

static void aht30_normalize_measurement(aht30_measurement_t *measurement)
{
    if (measurement == NULL)
    {
        return;
    }

    if (measurement->humidity_rh < 0.0f)
    {
        measurement->humidity_rh = 0.0f;
    }
    else if (measurement->humidity_rh > 100.0f)
    {
        measurement->humidity_rh = 100.0f;
    }
}

static aht30_status_t aht30_status_from_port(aht30_port_status_t port_status)
{
    switch (port_status)
    {
        case AHT30_PORT_OK:
            return AHT30_STATUS_OK;
        case AHT30_PORT_ERROR_TIMEOUT:
            return AHT30_STATUS_I2C_ERROR;
        default:
            return AHT30_STATUS_I2C_ERROR;
    }
}

#if AHT30_DRIVER_ENABLE_CRC_CHECK
static uint8_t aht30_crc8(const uint8_t *data, size_t length)
{
    uint8_t crc = 0xFFU;
    for (size_t i = 0; i < length; ++i)
    {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8U; ++bit)
        {
            if ((crc & 0x80U) != 0U)
            {
                crc = (uint8_t)((crc << 1U) ^ 0x31U);
            }
            else
            {
                crc <<= 1U;
            }
        }
    }
    return crc;
}
#endif
