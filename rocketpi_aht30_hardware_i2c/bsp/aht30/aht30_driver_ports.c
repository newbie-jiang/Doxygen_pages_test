#include "aht30_driver_ports.h"

#include "main.h"

#if AHT30_DRIVER_USE_SOFT_I2C
#include "../soft_i2c_control.h"
static soft_i2c_control_handle_t s_soft_i2c_handle;

static void aht30_soft_i2c_lazy_init(void)
{
    if (s_soft_i2c_handle.is_initialized == false)
    {
        const soft_i2c_control_config_t cfg = {
            .half_period_us = 5U,
            .port = soft_i2c_port_get_default(),
        };
        soft_i2c_control_init(&s_soft_i2c_handle, &cfg);
    }
}

static aht30_port_status_t aht30_soft_status_from_code(int32_t code)
{
    switch (code)
    {
        case 0:
            return AHT30_PORT_OK;
        case -1:
            return AHT30_PORT_ERROR_INVALID_PARAM;
        case -2:
            return AHT30_PORT_ERROR_TIMEOUT;
        case -3:
            return AHT30_PORT_ERROR_BUSY;
        default:
            return AHT30_PORT_ERROR_IO;
    }
}
#else
#include "i2c.h"
extern I2C_HandleTypeDef hi2c1;

static aht30_port_status_t aht30_hal_status_to_error(HAL_StatusTypeDef status)
{
    switch (status)
    {
        case HAL_OK:
            return AHT30_PORT_OK;
        case HAL_TIMEOUT:
            return AHT30_PORT_ERROR_TIMEOUT;
        case HAL_BUSY:
            return AHT30_PORT_ERROR_BUSY;
        default:
            return AHT30_PORT_ERROR_IO;
    }
}
#endif

aht30_port_status_t aht30_port_i2c_write(uint8_t address,
                                         const uint8_t *data,
                                         size_t length,
                                         uint32_t timeout_ms)
{
    if ((data == NULL) && (length > 0U))
    {
        return AHT30_PORT_ERROR_INVALID_PARAM;
    }

    if (length == 0U)
    {
        return AHT30_PORT_OK;
    }

#if AHT30_DRIVER_USE_SOFT_I2C
    aht30_soft_i2c_lazy_init();
    return aht30_soft_status_from_code(soft_i2c_control_write(&s_soft_i2c_handle,
                                                              address,
                                                              data,
                                                              length));
#else
    const HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&hi2c1,
                                                             (uint16_t)(address << 1U),
                                                             (uint8_t *)data,
                                                             (uint16_t)length,
                                                             timeout_ms);
    return aht30_hal_status_to_error(status);
#endif
}

aht30_port_status_t aht30_port_i2c_read(uint8_t address,
                                        uint8_t *data,
                                        size_t length,
                                        uint32_t timeout_ms)
{
    if ((data == NULL) && (length > 0U))
    {
        return AHT30_PORT_ERROR_INVALID_PARAM;
    }

    if (length == 0U)
    {
        return AHT30_PORT_OK;
    }

#if AHT30_DRIVER_USE_SOFT_I2C
    aht30_soft_i2c_lazy_init();
    return aht30_soft_status_from_code(soft_i2c_control_read(&s_soft_i2c_handle,
                                                             address,
                                                             data,
                                                             length));
#else
    const HAL_StatusTypeDef status = HAL_I2C_Master_Receive(&hi2c1,
                                                            (uint16_t)(address << 1U),
                                                            data,
                                                            (uint16_t)length,
                                                            timeout_ms);
    return aht30_hal_status_to_error(status);
#endif
}

void aht30_port_delay_ms(uint32_t delay_ms)
{
    HAL_Delay(delay_ms);
}

uint32_t aht30_port_get_tick_ms(void)
{
    return HAL_GetTick();
}
