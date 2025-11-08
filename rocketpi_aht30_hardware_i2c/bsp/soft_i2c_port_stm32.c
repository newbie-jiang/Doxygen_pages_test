#include "soft_i2c_control_ports.h"

extern uint32_t SystemCoreClock;

static void soft_i2c_default_scl_clk_enable(void)
{
    SOFT_I2C_SCL_GPIO_CLK_ENABLE();
}

static void soft_i2c_default_sda_clk_enable(void)
{
    SOFT_I2C_SDA_GPIO_CLK_ENABLE();
}

static void soft_i2c_port_enable_clock(const soft_i2c_port_pin_t *pin)
{
    if ((pin != NULL) && (pin->clk_enable != NULL))
    {
        pin->clk_enable();
    }
}

static void soft_i2c_stm32_port_init(void *context)
{
    soft_i2c_port_gpio_bus_t *bus = (soft_i2c_port_gpio_bus_t *)context;
    if ((bus == NULL) || (bus->scl.port == NULL) || (bus->sda.port == NULL))
    {
        return;
    }

    soft_i2c_port_enable_clock(&bus->scl);
    soft_i2c_port_enable_clock(&bus->sda);

    GPIO_InitTypeDef gpio = {0};
    gpio.Mode = GPIO_MODE_OUTPUT_OD;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;

    gpio.Pin = bus->scl.pin;
    HAL_GPIO_Init(bus->scl.port, &gpio);

    gpio.Pin = bus->sda.pin;
    HAL_GPIO_Init(bus->sda.port, &gpio);

    HAL_GPIO_WritePin(bus->scl.port, bus->scl.pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(bus->sda.port, bus->sda.pin, GPIO_PIN_SET);
}

static void soft_i2c_stm32_scl_high(void *context)
{
    soft_i2c_port_gpio_bus_t *bus = (soft_i2c_port_gpio_bus_t *)context;
    if ((bus == NULL) || (bus->scl.port == NULL))
    {
        return;
    }
    HAL_GPIO_WritePin(bus->scl.port, bus->scl.pin, GPIO_PIN_SET);
}

static void soft_i2c_stm32_scl_low(void *context)
{
    soft_i2c_port_gpio_bus_t *bus = (soft_i2c_port_gpio_bus_t *)context;
    if ((bus == NULL) || (bus->scl.port == NULL))
    {
        return;
    }
    HAL_GPIO_WritePin(bus->scl.port, bus->scl.pin, GPIO_PIN_RESET);
}

static void soft_i2c_stm32_sda_high(void *context)
{
    soft_i2c_port_gpio_bus_t *bus = (soft_i2c_port_gpio_bus_t *)context;
    if ((bus == NULL) || (bus->sda.port == NULL))
    {
        return;
    }
    HAL_GPIO_WritePin(bus->sda.port, bus->sda.pin, GPIO_PIN_SET);
}

static void soft_i2c_stm32_sda_low(void *context)
{
    soft_i2c_port_gpio_bus_t *bus = (soft_i2c_port_gpio_bus_t *)context;
    if ((bus == NULL) || (bus->sda.port == NULL))
    {
        return;
    }
    HAL_GPIO_WritePin(bus->sda.port, bus->sda.pin, GPIO_PIN_RESET);
}

static uint8_t soft_i2c_stm32_read_scl(void *context)
{
    soft_i2c_port_gpio_bus_t *bus = (soft_i2c_port_gpio_bus_t *)context;
    if ((bus == NULL) || (bus->scl.port == NULL))
    {
        return 0U;
    }
    return (uint8_t)HAL_GPIO_ReadPin(bus->scl.port, bus->scl.pin);
}

static uint8_t soft_i2c_stm32_read_sda(void *context)
{
    soft_i2c_port_gpio_bus_t *bus = (soft_i2c_port_gpio_bus_t *)context;
    if ((bus == NULL) || (bus->sda.port == NULL))
    {
        return 0U;
    }
    return (uint8_t)HAL_GPIO_ReadPin(bus->sda.port, bus->sda.pin);
}

static void soft_i2c_stm32_delay(void *context, uint32_t delay_us)
{
    (void)context;

    if (delay_us == 0U)
    {
        __NOP();
        return;
    }

    uint32_t iterations = SystemCoreClock / 1000000U;
    if (iterations == 0U)
    {
        iterations = 1U;
    }
    iterations /= 5U;
    if (iterations == 0U)
    {
        iterations = 1U;
    }

    for (uint32_t us = 0; us < delay_us; ++us)
    {
        for (volatile uint32_t i = 0; i < iterations; ++i)
        {
            __NOP();
        }
    }
}

static soft_i2c_port_gpio_bus_t s_default_bus = {
    .scl =
        {
            .port = SOFT_I2C_SCL_GPIO_Port,
            .pin = SOFT_I2C_SCL_Pin,
            .clk_enable = soft_i2c_default_scl_clk_enable,
        },
    .sda =
        {
            .port = SOFT_I2C_SDA_GPIO_Port,
            .pin = SOFT_I2C_SDA_Pin,
            .clk_enable = soft_i2c_default_sda_clk_enable,
        },
};

static const soft_i2c_port_ops_t s_stm32_port_ops = {
    .init = soft_i2c_stm32_port_init,
    .scl_high = soft_i2c_stm32_scl_high,
    .scl_low = soft_i2c_stm32_scl_low,
    .sda_high = soft_i2c_stm32_sda_high,
    .sda_low = soft_i2c_stm32_sda_low,
    .read_scl = soft_i2c_stm32_read_scl,
    .read_sda = soft_i2c_stm32_read_sda,
    .delay_us = soft_i2c_stm32_delay,
};

static soft_i2c_port_t s_default_port = {
    .context = &s_default_bus,
    .ops = &s_stm32_port_ops,
};

const soft_i2c_port_t *soft_i2c_port_get_default(void)
{
    return &s_default_port;
}
