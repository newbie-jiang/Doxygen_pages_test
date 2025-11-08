#include "soft_i2c_control.h"

#include <string.h>

#include "soft_i2c_control_ports.h"

#define SOFT_I2C_DEFAULT_HALF_PERIOD_US (50U)
#define SOFT_I2C_ACK_OK                 (0)
#define SOFT_I2C_ACK_FAIL               (1)
#define SOFT_I2C_STRETCH_MIN_TIMEOUT_US (2000U)

static uint32_t soft_i2c_get_half_period(const soft_i2c_control_handle_t *handle);
static void soft_i2c_bus_idle(const soft_i2c_port_t *port, uint32_t half_period_us);
static void soft_i2c_start(const soft_i2c_port_t *port, uint32_t half_period_us);
static void soft_i2c_stop(const soft_i2c_port_t *port, uint32_t half_period_us);
static uint8_t soft_i2c_write_byte(const soft_i2c_port_t *port,
                                   uint8_t byte,
                                   uint32_t half_period_us);
static uint8_t soft_i2c_read_byte(const soft_i2c_port_t *port, uint32_t half_period_us);
static void soft_i2c_send_ack(const soft_i2c_port_t *port, uint8_t ack, uint32_t half_period_us);
static uint8_t soft_i2c_wait_scl_high(const soft_i2c_port_t *port,
                                      uint32_t half_period_us,
                                      uint32_t extra_delay_us);
static uint32_t soft_i2c_calc_stretch_timeout(uint32_t half_period_us);

void soft_i2c_control_init(soft_i2c_control_handle_t *handle,
                           const soft_i2c_control_config_t *config)
{
    if (handle == NULL)
    {
        return;
    }

    memset(handle, 0, sizeof(*handle));
    uint32_t half_period = SOFT_I2C_DEFAULT_HALF_PERIOD_US;
    const soft_i2c_port_t *port = soft_i2c_port_get_default();

    if (config != NULL)
    {
        if (config->half_period_us != 0U)
        {
            half_period = config->half_period_us;
        }

        if (config->port != NULL)
        {
            port = config->port;
        }
    }

    handle->config.half_period_us = half_period;
    handle->config.port = port;

    if (port == NULL)
    {
        return;
    }

    soft_i2c_port_init(port);
    soft_i2c_bus_idle(port, half_period);
    handle->is_initialized = true;
}

int32_t soft_i2c_control_write(soft_i2c_control_handle_t *handle,
                               uint8_t address,
                               const uint8_t *data,
                               size_t length)
{
    if ((handle == NULL) || (handle->is_initialized == false))
    {
        return -1;
    }

    if ((data == NULL) && (length > 0U))
    {
        return -1;
    }

    if (length == 0U)
    {
        return 0;
    }

    const uint32_t half_period = soft_i2c_get_half_period(handle);
    const soft_i2c_port_t *port = handle->config.port;
    if (port == NULL)
    {
        return -1;
    }

    soft_i2c_start(port, half_period);

    if (soft_i2c_write_byte(port, (uint8_t)(address << 1U), half_period) == SOFT_I2C_ACK_FAIL)
    {
        soft_i2c_stop(port, half_period);
        return -2;
    }

    for (size_t i = 0; i < length; ++i)
    {
        if (soft_i2c_write_byte(port, data[i], half_period) == SOFT_I2C_ACK_FAIL)
        {
            soft_i2c_stop(port, half_period);
            return -2;
        }
    }

    soft_i2c_stop(port, half_period);
    return 0;
}

int32_t soft_i2c_control_read(soft_i2c_control_handle_t *handle,
                              uint8_t address,
                              uint8_t *data,
                              size_t length)
{
    if ((handle == NULL) || (handle->is_initialized == false))
    {
        return -1;
    }

    if ((data == NULL) && (length > 0U))
    {
        return -1;
    }

    if (length == 0U)
    {
        return 0;
    }

    const uint32_t half_period = soft_i2c_get_half_period(handle);
    const soft_i2c_port_t *port = handle->config.port;
    if (port == NULL)
    {
        return -1;
    }

    soft_i2c_start(port, half_period);

    if (soft_i2c_write_byte(port, (uint8_t)((address << 1U) | 0x01U), half_period) ==
        SOFT_I2C_ACK_FAIL)
    {
        soft_i2c_stop(port, half_period);
        return -2;
    }

    for (size_t i = 0; i < length; ++i)
    {
        data[i] = soft_i2c_read_byte(port, half_period);
        soft_i2c_send_ack(port,
                          (i + 1U) == length ? SOFT_I2C_ACK_FAIL : SOFT_I2C_ACK_OK,
                          half_period);
    }

    soft_i2c_stop(port, half_period);
    return 0;
}

static uint32_t soft_i2c_get_half_period(const soft_i2c_control_handle_t *handle)
{
    if ((handle == NULL) || (handle->config.half_period_us == 0U))
    {
        return SOFT_I2C_DEFAULT_HALF_PERIOD_US;
    }
    return handle->config.half_period_us;
}

static void soft_i2c_bus_idle(const soft_i2c_port_t *port, uint32_t half_period_us)
{
    if (port == NULL)
    {
        return;
    }

    soft_i2c_port_sda_high(port);
    soft_i2c_port_scl_high(port);
    soft_i2c_port_delay_us(port, half_period_us);
}

static void soft_i2c_start(const soft_i2c_port_t *port, uint32_t half_period_us)
{
    if (port == NULL)
    {
        return;
    }

    soft_i2c_port_sda_high(port);
    soft_i2c_port_scl_high(port);
    soft_i2c_port_delay_us(port, half_period_us);
    soft_i2c_port_sda_low(port);
    soft_i2c_port_delay_us(port, half_period_us);
    soft_i2c_port_scl_low(port);
}

static void soft_i2c_stop(const soft_i2c_port_t *port, uint32_t half_period_us)
{
    if (port == NULL)
    {
        return;
    }

    soft_i2c_port_sda_low(port);
    soft_i2c_port_delay_us(port, half_period_us);
    soft_i2c_port_scl_high(port);
    soft_i2c_port_delay_us(port, half_period_us);
    soft_i2c_port_sda_high(port);
    soft_i2c_port_delay_us(port, half_period_us);
}

static uint8_t soft_i2c_write_byte(const soft_i2c_port_t *port,
                                   uint8_t byte,
                                   uint32_t half_period_us)
{
    if (port == NULL)
    {
        return SOFT_I2C_ACK_FAIL;
    }

    const uint32_t stretch_timeout = soft_i2c_calc_stretch_timeout(half_period_us);
    for (uint32_t bit = 0; bit < 8U; ++bit)
    {
        if ((byte & 0x80U) != 0U)
        {
            soft_i2c_port_sda_high(port);
        }
        else
        {
            soft_i2c_port_sda_low(port);
        }

        byte <<= 1U;

        soft_i2c_port_delay_us(port, half_period_us);
        soft_i2c_port_scl_high(port);
        if (soft_i2c_wait_scl_high(port, half_period_us, stretch_timeout) != 0U)
        {
            return SOFT_I2C_ACK_FAIL;
        }
        soft_i2c_port_delay_us(port, half_period_us);
        soft_i2c_port_scl_low(port);
    }

    soft_i2c_port_sda_high(port);
    soft_i2c_port_delay_us(port, half_period_us);
    soft_i2c_port_scl_high(port);
    if (soft_i2c_wait_scl_high(port, half_period_us, stretch_timeout) != 0U)
    {
        return SOFT_I2C_ACK_FAIL;
    }

    soft_i2c_port_delay_us(port, half_period_us / 2U);
    const uint8_t ack = soft_i2c_port_read_sda(port);
    soft_i2c_port_delay_us(port, half_period_us - (half_period_us / 2U));
    soft_i2c_port_scl_low(port);
    return ack;
}

static uint8_t soft_i2c_read_byte(const soft_i2c_port_t *port, uint32_t half_period_us)
{
    if (port == NULL)
    {
        return 0U;
    }

    uint8_t value = 0U;
    soft_i2c_port_sda_high(port);
    const uint32_t stretch_timeout = soft_i2c_calc_stretch_timeout(half_period_us);

    for (uint32_t bit = 0; bit < 8U; ++bit)
    {
        value <<= 1U;
        soft_i2c_port_delay_us(port, half_period_us);
        soft_i2c_port_scl_high(port);
        soft_i2c_wait_scl_high(port, half_period_us, stretch_timeout);
        soft_i2c_port_delay_us(port, half_period_us / 2U);
        if (soft_i2c_port_read_sda(port) != 0U)
        {
            value |= 0x01U;
        }
        soft_i2c_port_delay_us(port, half_period_us - (half_period_us / 2U));
        soft_i2c_port_scl_low(port);
    }

    return value;
}

static void soft_i2c_send_ack(const soft_i2c_port_t *port, uint8_t ack, uint32_t half_period_us)
{
    if (port == NULL)
    {
        return;
    }

    const uint32_t stretch_timeout = soft_i2c_calc_stretch_timeout(half_period_us);
    if (ack == SOFT_I2C_ACK_OK)
    {
        soft_i2c_port_sda_low(port);
    }
    else
    {
        soft_i2c_port_sda_high(port);
    }

    soft_i2c_port_delay_us(port, half_period_us);
    soft_i2c_port_scl_high(port);
    soft_i2c_wait_scl_high(port, half_period_us, stretch_timeout);
    soft_i2c_port_delay_us(port, half_period_us);
    soft_i2c_port_scl_low(port);
    soft_i2c_port_sda_high(port);
}

static uint8_t soft_i2c_wait_scl_high(const soft_i2c_port_t *port,
                                      uint32_t half_period_us,
                                      uint32_t extra_delay_us)
{
    if (port == NULL)
    {
        return 1U;
    }

    uint32_t elapsed = 0U;
    const uint32_t step = (half_period_us > 0U) ? half_period_us : 1U;
    while (soft_i2c_port_read_scl(port) == 0U)
    {
        if (elapsed >= extra_delay_us)
        {
            return 1U;
        }
        soft_i2c_port_delay_us(port, step);
        elapsed += step;
    }
    return 0U;
}

static uint32_t soft_i2c_calc_stretch_timeout(uint32_t half_period_us)
{
    uint32_t timeout = half_period_us * 32U;
    if (timeout < SOFT_I2C_STRETCH_MIN_TIMEOUT_US)
    {
        timeout = SOFT_I2C_STRETCH_MIN_TIMEOUT_US;
    }
    return timeout;
}
