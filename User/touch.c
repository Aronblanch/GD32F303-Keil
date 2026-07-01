#include "touch.h"

static void touch_gpio_init(void)
{
    rcu_periph_clock_enable(TP_RCU);
    gpio_init(TP_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, TP_SCK_PIN);
    gpio_init(TP_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, TP_PEN_PIN);
    gpio_init(TP_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, TP_MISO_PIN);
    gpio_init(TP_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, TP_MOSI_PIN);
    gpio_init(TP_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, TP_CS_PIN);
    TP_CS_SET();
    TP_SCK_CLR();
    TP_MOSI_CLR();
}

static void tp_spi_write_byte(uint8_t byte)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        if (byte & 0x80) { TP_MOSI_SET(); } else { TP_MOSI_CLR(); }
        byte <<= 1;
        TP_SCK_SET();
        TP_SCK_CLR();
    }
}

static uint16_t tp_spi_read_adc(uint8_t cmd)
{
    uint8_t  i;
    uint16_t val = 0;
    TP_CS_CLR();
    tp_spi_write_byte(cmd);
    /* 16个时钟周期: 1 NULL bit + 12 data bits + 3 trailing bits */
    for (i = 0; i < 16; i++) {
        val <<= 1;
        TP_SCK_SET();
        if (TP_MISO_READ()) { val |= 0x01; }
        TP_SCK_CLR();
    }
    TP_CS_SET();
    /* val[15]=NULL, val[14:3]=D11:D0, val[2:0]=trailing zeros */
    return (val >> 3) & 0x0FFF;
}

#define SAMPLE_COUNT    5
#define JITTER_THRESH   100

static uint8_t tp_read_filtered(uint8_t cmd, uint16_t *value)
{
    uint16_t buf[SAMPLE_COUNT];
    uint32_t sum;
    uint8_t  i, j;
    uint16_t tmp;
    for (i = 0; i < SAMPLE_COUNT; i++) { buf[i] = tp_spi_read_adc(cmd); }
    for (i = 0; i < SAMPLE_COUNT - 1; i++) {
        for (j = 0; j < SAMPLE_COUNT - 1 - i; j++) {
            if (buf[j] > buf[j + 1]) {
                tmp = buf[j]; buf[j] = buf[j + 1]; buf[j + 1] = tmp;
            }
        }
    }
    if ((buf[SAMPLE_COUNT - 1] - buf[0]) > JITTER_THRESH) { return 0; }
    sum = 0;
    for (i = 1; i < SAMPLE_COUNT - 1; i++) { sum += buf[i]; }
    *value = (uint16_t)(sum / (SAMPLE_COUNT - 2));
    return 1;
}

/* --- Public API --- */

void touch_init(void)
{
    touch_gpio_init();
}

uint8_t touch_is_pressed(void)
{
    return (TP_PEN_READ() == RESET) ? 1u : 0u;
}

uint8_t touch_read_xy(uint16_t *x, uint16_t *y)
{
    uint16_t adc_x, adc_y;
    int32_t  screen_x, screen_y;
    if (!touch_is_pressed()) { return 0; }
    if (!tp_read_filtered(XPT2046_CMD_X, &adc_x)) { return 0; }
    if (!tp_read_filtered(XPT2046_CMD_Y, &adc_y)) { return 0; }
    screen_x = ((int32_t)(adc_x - TP_X_MIN) * TP_LCD_WIDTH) / (TP_X_MAX - TP_X_MIN);
    screen_y = ((int32_t)(adc_y - TP_Y_MIN) * TP_LCD_HEIGHT) / (TP_Y_MAX - TP_Y_MIN);
    if (screen_x < 0)              screen_x = 0;
    if (screen_x >= TP_LCD_WIDTH)  screen_x = TP_LCD_WIDTH  - 1;
    if (screen_y < 0)              screen_y = 0;
    if (screen_y >= TP_LCD_HEIGHT) screen_y = TP_LCD_HEIGHT - 1;
    *x = (uint16_t)screen_x;
    *y = (uint16_t)screen_y;
    return 1;
}

uint8_t touch_get_state(touch_state_t *state)
{
    state->pressed = touch_read_xy(&state->x, &state->y);
    return state->pressed;
}