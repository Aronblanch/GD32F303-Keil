#include "sys.h"
#include "delay.h"
#include "led.h"
#include "lcd.h"
#include "touch.h"
#include "exti.h"
#include "gd32f30x_it.h"
#include <stdio.h>

int main(void)
{
    uint16_t tx, ty;

    delay_init(120);
    led_init();
    lcd_init();
    touch_init();
    exti_button_init();

    printf("\r\n===== GD32F303 LCD+Touch Demo =====\r\n");
    printf("[BOOT] LCD: ST7789 240x320, Touch: XPT2046\r\n");

    /* 矢量图形测试 */
    lcd_clear(GRAY);
    delay_ms(500);
    printf("[INFO] Vector graphics test start\r\n");

    /* 显示文字：LCD测试 */
    lcd_show_char_8x16(80, 10, &test_str[0], BLACK);
    lcd_show_char_8x16(88, 10, &test_str[16], BLACK);
    lcd_show_char_8x16(96, 10, &test_str[32], BLACK);
    lcd_show_char_16x16(108, 10, &test_str[48], BLACK);
    lcd_show_char_16x16(124, 10, &test_str[80], BLACK);
    lcd_show_char_16x16(140, 10, &test_str[112], BLACK);
    delay_ms(500);

    /* 1. 红色直线 */
    lcd_draw_line(10, 10, 230, 60, RED);
    delay_ms(500);

    /* 2. 黄色矩形边框 */
    lcd_draw_rect(10, 80, 110, 130, YELLOW);
    delay_ms(500);

    /* 3. 蓝色填充矩形 + 确定文字 */
    lcd_fill_rect(120, 80, 220, 130, BLUE);
    lcd_show_char_16x16(154, 97, &char_confirm[0 * 32], BLACK);
    lcd_show_char_16x16(170, 97, &char_confirm[1 * 32], BLACK);
    delay_ms(500);

    /* 4. 紫色圆形边框 */
    lcd_draw_circle(60, 210, 40, PURPLE);
    delay_ms(500);

    /* 5. 绿色填充圆形 + LED1文字 */
    lcd_fill_circle(180, 210, 40, GREEN);
    lcd_show_char_8x16(164, 202, &char_led1[0 * 16], BLACK);
    lcd_show_char_8x16(172, 202, &char_led1[1 * 16], BLACK);
    lcd_show_char_8x16(180, 202, &char_led1[2 * 16], BLACK);
    lcd_show_char_8x16(188, 202, &char_led1[3 * 16], BLACK);
    delay_ms(500);

    /* 6. 棕色三角形边框 */
    lcd_draw_triangle(10, 280, 55, 315, 100, 280, BROWN);
    delay_ms(500);

    /* 7. 粉色填充三角形 */
    lcd_fill_triangle(130, 280, 175, 315, 220, 280, PINK);
    delay_ms(500);

    printf("[INFO] Vector graphics test done, interactive mode\r\n");

    /* ===== 交互模式：触摸控制LED，KEY1进入绘画 ===== */
    {
        uint8_t touch_was_pressed = 0;
        uint8_t led0_state = 0;
        uint8_t led1_state = 0;
        uint8_t pressed;

        while (1)
        {
            pressed = touch_read_xy(&tx, &ty);

            /* 上升沿检测 */
            if (pressed && !touch_was_pressed)
            {
                /* 触摸矩形(120,80)-(220,130) -> 切换LED0 */
                if (tx >= 120 && tx <= 220 && ty >= 80 && ty <= 130)
                {
                    led0_state = !led0_state;
                    led0_set(led0_state);
                    printf("[LED0] %s\r\n", led0_state ? "ON" : "OFF");
                }
                /* 触摸圆形(180,210) r=40 -> 切换LED1 */
                else if (((int16_t)tx - 180) * ((int16_t)tx - 180) +
                             ((int16_t)ty - 210) * ((int16_t)ty - 210) <=
                         1600)
                {
                    led1_state = !led1_state;
                    led1_set(led1_state);
                    printf("[LED1] %s\r\n", led1_state ? "ON" : "OFF");
                }
            }
            touch_was_pressed = pressed;

            /* KEY0(PA13, EXTI13) -> 显示图片 */
            if (flag_read)
            {
                flag_read = 0;
                lcd_show_image(0, 0); /* 显示图片 */
                printf("[INFO] Show image\r\n");
            }

            /* KEY1(PA15, EXTI15) -> 清屏，进入绘画模式 */
            if (flag_write)
            {
                flag_write = 0;
                lcd_clear(GRAY);
                printf("[INFO] Enter touch draw mode\r\n");
                break;
            }

            delay_ms(10);
        }
    }

    /* ===== 绘画模式 ===== */
    while (1)
    {
        if (touch_read_xy(&tx, &ty))
        {
            lcd_draw_point(tx, ty, BLACK);
        }
        delay_ms(5);
    }
}
