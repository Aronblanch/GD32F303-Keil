#include "at24c02.h"
#include "delay.h"
#include "gd32f30x_gpio.h"
#include "gd32f30x_rcu.h"

#define AT24C02_I2C_PORT      GPIOC
#define AT24C02_SDA_PIN       GPIO_PIN_11
#define AT24C02_SCL_PIN       GPIO_PIN_12
#define AT24C02_DEV_ADDR      0xA0U
#define AT24C02_ACK_TIMEOUT   250U
#define AT24C02_BUS_TIMEOUT   500U

static void at24c02_i2c_delay(void)
{
    delay_us(5);
}

static void at24c02_sda_high(void)
{
    gpio_bit_set(AT24C02_I2C_PORT, AT24C02_SDA_PIN);
}

static void at24c02_sda_low(void)
{
    gpio_bit_reset(AT24C02_I2C_PORT, AT24C02_SDA_PIN);
}

static void at24c02_scl_high(void)
{
    gpio_bit_set(AT24C02_I2C_PORT, AT24C02_SCL_PIN);
}

static void at24c02_scl_low(void)
{
    gpio_bit_reset(AT24C02_I2C_PORT, AT24C02_SCL_PIN);
}

static FlagStatus at24c02_sda_read(void)
{
    return gpio_input_bit_get(AT24C02_I2C_PORT, AT24C02_SDA_PIN);
}

static void at24c02_start(void)
{
    at24c02_sda_high();
    at24c02_scl_high();
    at24c02_i2c_delay();
    at24c02_sda_low();
    at24c02_i2c_delay();
    at24c02_scl_low();
}

static void at24c02_stop(void)
{
    at24c02_scl_low();
    at24c02_sda_low();
    at24c02_i2c_delay();
    at24c02_scl_high();
    at24c02_i2c_delay();
    at24c02_sda_high();
    at24c02_i2c_delay();
}

static uint8_t at24c02_wait_ack(void)
{
    uint16_t timeout = 0;

    at24c02_sda_high();
    at24c02_i2c_delay();
    at24c02_scl_high();
    at24c02_i2c_delay();

    while (at24c02_sda_read() != RESET)
    {
        timeout++;
        if (timeout >= AT24C02_ACK_TIMEOUT)
        {
            at24c02_stop();
            return 0;
        }
    }

    at24c02_scl_low();
    return 1;
}

static void at24c02_send_ack(void)
{
    at24c02_scl_low();
    at24c02_sda_low();
    at24c02_i2c_delay();
    at24c02_scl_high();
    at24c02_i2c_delay();
    at24c02_scl_low();
    at24c02_sda_high();
}

static void at24c02_send_nack(void)
{
    at24c02_scl_low();
    at24c02_sda_high();
    at24c02_i2c_delay();
    at24c02_scl_high();
    at24c02_i2c_delay();
    at24c02_scl_low();
}

static void at24c02_send_byte(uint8_t data)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        at24c02_scl_low();
        if (data & 0x80U)
        {
            at24c02_sda_high();
        }
        else
        {
            at24c02_sda_low();
        }
        data <<= 1;
        at24c02_i2c_delay();
        at24c02_scl_high();
        at24c02_i2c_delay();
    }

    at24c02_scl_low();
}

static uint8_t at24c02_read_data_byte(void)
{
    uint8_t i;
    uint8_t data = 0;

    at24c02_sda_high();

    for (i = 0; i < 8; i++)
    {
        data <<= 1;
        at24c02_scl_low();
        at24c02_i2c_delay();
        at24c02_scl_high();
        if (at24c02_sda_read() != RESET)
        {
            data |= 0x01U;
        }
        at24c02_i2c_delay();
    }

    at24c02_scl_low();
    return data;
}

static uint8_t at24c02_wait_ready(void)
{
    uint16_t timeout = 0;

    while (timeout < AT24C02_BUS_TIMEOUT)
    {
        at24c02_start();
        at24c02_send_byte(AT24C02_DEV_ADDR);
        if (at24c02_wait_ack() != 0U)
        {
            at24c02_stop();
            return 1;
        }

        delay_us(20);
        timeout++;
    }

    return 0;
}

static uint8_t at24c02_write_page(uint8_t addr, const uint8_t *buf, uint8_t len)
{
    uint8_t i;

    at24c02_start();
    at24c02_send_byte(AT24C02_DEV_ADDR);
    if (at24c02_wait_ack() == 0U)
    {
        return 0;
    }

    at24c02_send_byte(addr);
    if (at24c02_wait_ack() == 0U)
    {
        return 0;
    }

    for (i = 0; i < len; i++)
    {
        at24c02_send_byte(buf[i]);
        if (at24c02_wait_ack() == 0U)
        {
            return 0;
        }
    }

    at24c02_stop();
    return at24c02_wait_ready();
}

void at24c02_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOC);

    gpio_init(AT24C02_I2C_PORT,
              GPIO_MODE_OUT_OD,
              GPIO_OSPEED_50MHZ,
              AT24C02_SDA_PIN | AT24C02_SCL_PIN);

    at24c02_sda_high();
    at24c02_scl_high();
}

uint8_t at24c02_write_byte(uint8_t addr, uint8_t data)
{
    return at24c02_write_page(addr, &data, 1U);
}

uint8_t at24c02_read_byte(uint8_t addr, uint8_t *data)
{
    return at24c02_read_buffer(addr, data, 1U);
}

uint8_t at24c02_write_buffer(uint8_t addr, const uint8_t *buf, uint16_t len)
{
    uint8_t page_space;
    uint8_t write_len;

    if ((buf == 0) || ((uint16_t)addr + len > AT24C02_SIZE))
    {
        return 0;
    }

    while (len > 0U)
    {
        page_space = AT24C02_PAGE_SIZE - (addr % AT24C02_PAGE_SIZE);
        write_len = (len < page_space) ? (uint8_t)len : page_space;

        if (at24c02_write_page(addr, buf, write_len) == 0U)
        {
            return 0;
        }

        addr += write_len;
        buf += write_len;
        len -= write_len;
    }

    return 1;
}

uint8_t at24c02_read_buffer(uint8_t addr, uint8_t *buf, uint16_t len)
{
    uint16_t i;

    if ((buf == 0) || ((uint16_t)addr + len > AT24C02_SIZE) || (len == 0U))
    {
        return 0;
    }

    at24c02_start();
    at24c02_send_byte(AT24C02_DEV_ADDR);
    if (at24c02_wait_ack() == 0U)
    {
        return 0;
    }

    at24c02_send_byte(addr);
    if (at24c02_wait_ack() == 0U)
    {
        return 0;
    }

    at24c02_start();
    at24c02_send_byte(AT24C02_DEV_ADDR | 0x01U);
    if (at24c02_wait_ack() == 0U)
    {
        return 0;
    }

    for (i = 0; i < len; i++)
    {
        buf[i] = at24c02_read_data_byte();
        if (i + 1U < len)
        {
            at24c02_send_ack();
        }
        else
        {
            at24c02_send_nack();
        }
    }

    at24c02_stop();
    return 1;
}
