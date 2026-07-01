#ifndef __TOUCH_H
#define __TOUCH_H

#include "gd32f30x.h"

/* 触摸引脚定义 */
#define TP_PORT         GPIOC
#define TP_RCU          RCU_GPIOC

#define TP_CS_PIN       GPIO_PIN_13
#define TP_SCK_PIN      GPIO_PIN_0
#define TP_PEN_PIN      GPIO_PIN_1
#define TP_MISO_PIN     GPIO_PIN_2
#define TP_MOSI_PIN     GPIO_PIN_3

/* 引脚操作宏 */
#define TP_CS_SET()     gpio_bit_set(TP_PORT, TP_CS_PIN)
#define TP_CS_CLR()     gpio_bit_reset(TP_PORT, TP_CS_PIN)
#define TP_SCK_SET()    gpio_bit_set(TP_PORT, TP_SCK_PIN)
#define TP_SCK_CLR()    gpio_bit_reset(TP_PORT, TP_SCK_PIN)
#define TP_MOSI_SET()   gpio_bit_set(TP_PORT, TP_MOSI_PIN)
#define TP_MOSI_CLR()   gpio_bit_reset(TP_PORT, TP_MOSI_PIN)
#define TP_MISO_READ()  gpio_input_bit_get(TP_PORT, TP_MISO_PIN)
#define TP_PEN_READ()   gpio_input_bit_get(TP_PORT, TP_PEN_PIN)

/* XPT2046命令字节 */
#define XPT2046_CMD_X   0xD0    /* 读X坐标: S=1, A2A1A0=101, MODE=0(12bit), SER=0(差分) */
#define XPT2046_CMD_Y   0x90    /* 读Y坐标: S=1, A2A1A0=001, MODE=0(12bit), SER=0(差分) */

/* 触摸校准参数（默认值，可根据实际校准调整） */
#define TP_X_MIN        200
#define TP_X_MAX        3900
#define TP_Y_MIN        200
#define TP_Y_MAX        3900

/* 屏幕尺寸 */
#define TP_LCD_WIDTH    240
#define TP_LCD_HEIGHT   320

/* 触摸状态 */
typedef struct {
    uint16_t x;         /* 屏幕X坐标 */
    uint16_t y;         /* 屏幕Y坐标 */
    uint8_t  pressed;   /* 1=按下, 0=松开 */
} touch_state_t;

/* 函数声明 */
void touch_init(void);
uint8_t touch_is_pressed(void);
uint8_t touch_read_xy(uint16_t *x, uint16_t *y);
uint8_t touch_get_state(touch_state_t *state);

#endif
