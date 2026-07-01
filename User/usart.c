#include "usart.h"
#include <stdio.h>
#include "gd32f30x_usart.h"
#include "gd32f30x_gpio.h"
#include "gd32f30x_rcu.h"
#include "gd32f30x_misc.h"

/* ring buffer for RX */
static volatile uint8_t rx_buf[256];
static volatile uint16_t rx_head = 0;
static volatile uint16_t rx_tail = 0;

void usart0_init(uint32_t baudrate)
{
    /* enable clocks */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART0);

    /* configure PA9 (TX) as alternate function push-pull, PA10 (RX) as input floating */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);

    /* USART configuration */
    usart_deinit(USART0);
    usart_baudrate_set(USART0, baudrate);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_enable(USART0);

    /* enable receive interrupt and NVIC */
    usart_interrupt_enable(USART0, USART_INT_RBNE);
    nvic_irq_enable(USART0_IRQn, 0U, 0U);
}

int usart0_send(const uint8_t *buf, uint32_t len)
{
    uint32_t i;
    for (i = 0; i < len; i++)
    {
        /* wait until transmit data buffer empty */
        while (RESET == usart_flag_get(USART0, USART_FLAG_TBE))
            ;
        usart_data_transmit(USART0, buf[i]);
    }
    return (int)len;
}

int usart0_getchar_nonblock(uint8_t *c)
{
    if (rx_head == rx_tail)
    {
        return -1; /* empty */
    }
    *c = rx_buf[rx_tail++];
    if (rx_tail >= sizeof(rx_buf))
        rx_tail = 0;
    return 0;
}

/* IRQ handler for USART0 - push received byte into ring buffer */
void USART0_IRQHandler(void)
{
    if (SET == usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE))
    {
        uint8_t ch = (uint8_t)usart_data_receive(USART0);
        uint16_t next = rx_head + 1;
        if (next >= sizeof(rx_buf))
            next = 0;
        /* if buffer full, drop character */
        if (next != rx_tail)
        {
            rx_buf[rx_head] = ch;
            rx_head = next;
        }
    }
}

/* redirect fputc to usart0 for printf support */
int fputc(int ch, FILE *f)
{
    uint8_t c = (uint8_t)ch;
    usart0_send(&c, 1);
    return ch;
}

/* For toolchains expecting _write */
int _write(int fd, const void *buf, size_t count)
{
    (void)fd;
    usart0_send((const uint8_t *)buf, (uint32_t)count);
    return (int)count;
}
