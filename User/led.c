#include "led.h"
#include "timer.h"
#include "gd32f30x_rcu.h"
#include "gd32f30x_gpio.h"

/**
 * @brief  LED初始化
 *         LED0(PA8): 通用推挽输出, 默认熄灭
 *         LED1(PD2): 通用推挽输出, 默认熄灭
 */
void led_init(void)
{
    /* 使能GPIO时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOD);

    /* LED0(PA8): 通用推挽输出, 默认熄灭(共阳极, 高电平=灭) */
    gpio_init(LED0_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LED0_PIN);
    gpio_bit_set(LED0_PORT, LED0_PIN);

    /* LED1(PD2): 通用推挽输出, 默认熄灭 */
    gpio_init(LED1_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, LED1_PIN);
    gpio_bit_set(LED1_PORT, LED1_PIN);

    /* 不再使用TIMER2闪烁，由触摸手动控制 */
}

void led0_set(uint8_t on)
{
    if (on)
    {
        gpio_bit_reset(LED0_PORT, LED0_PIN); /* 低电平点亮(共阳极) */
    }
    else
    {
        gpio_bit_set(LED0_PORT, LED0_PIN);
    }
}

void led1_set(uint8_t on)
{
    if (on)
    {
        gpio_bit_reset(LED1_PORT, LED1_PIN);
    }
    else
    {
        gpio_bit_set(LED1_PORT, LED1_PIN);
    }
}
