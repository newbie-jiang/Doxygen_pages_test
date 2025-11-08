#include "soft_i2c_control_ports.h"

void soft_i2c_port_init(const soft_i2c_port_t *port)
{
    if ((port == NULL) || (port->ops == NULL) || (port->ops->init == NULL))
    {
        return;
    }

    port->ops->init(port->context);
}

void soft_i2c_port_scl_high(const soft_i2c_port_t *port)
{
    if ((port == NULL) || (port->ops == NULL) || (port->ops->scl_high == NULL))
    {
        return;
    }

    port->ops->scl_high(port->context);
}

void soft_i2c_port_scl_low(const soft_i2c_port_t *port)
{
    if ((port == NULL) || (port->ops == NULL) || (port->ops->scl_low == NULL))
    {
        return;
    }

    port->ops->scl_low(port->context);
}

void soft_i2c_port_sda_high(const soft_i2c_port_t *port)
{
    if ((port == NULL) || (port->ops == NULL) || (port->ops->sda_high == NULL))
    {
        return;
    }

    port->ops->sda_high(port->context);
}

void soft_i2c_port_sda_low(const soft_i2c_port_t *port)
{
    if ((port == NULL) || (port->ops == NULL) || (port->ops->sda_low == NULL))
    {
        return;
    }

    port->ops->sda_low(port->context);
}

uint8_t soft_i2c_port_read_scl(const soft_i2c_port_t *port)
{
    if ((port == NULL) || (port->ops == NULL) || (port->ops->read_scl == NULL))
    {
        return 0U;
    }

    return port->ops->read_scl(port->context);
}

uint8_t soft_i2c_port_read_sda(const soft_i2c_port_t *port)
{
    if ((port == NULL) || (port->ops == NULL) || (port->ops->read_sda == NULL))
    {
        return 0U;
    }

    return port->ops->read_sda(port->context);
}

void soft_i2c_port_delay_us(const soft_i2c_port_t *port, uint32_t delay_us)
{
    if ((port == NULL) || (port->ops == NULL) || (port->ops->delay_us == NULL))
    {
        return;
    }

    port->ops->delay_us(port->context, delay_us);
}
