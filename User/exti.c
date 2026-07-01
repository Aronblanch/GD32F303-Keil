#include "exti.h"
#include "gd32f30x_gpio.h"
#include "gd32f30x_exti.h"
#include "gd32f30x_misc.h"
#include "sys.h"

/**
 * @brief   按键GPIO和外部中断初始化
 * @param   无
 * @retval  无
 */
void exti_button_init(void)
{
    /* 使能GPIOA时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);

    /* 使能AFIO时钟 */
    rcu_periph_clock_enable(RCU_AF);

    /* 初始化PA0(WK_UP)为输入 */
    gpio_init(WK_UP_INPUT_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, WK_UP_PIN);

    /* 初始化PA13(KEY0)为输入 */
    gpio_init(KEY0_INPUT_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, KEY0_PIN);

    /* 初始化PA15(KEY1)为输入 */
    gpio_init(KEY1_INPUT_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, KEY1_PIN);

    /* 配置GPIO到EXTI的映射 */
    /* PA0 -> EXTI0 (在AFIO_EXTISS0中配置) */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOA, GPIO_PIN_SOURCE_0);

    /* PA13 -> EXTI13 (在AFIO_EXTISS3中配置) */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOA, GPIO_PIN_SOURCE_13);

    /* PA15 -> EXTI15 (在AFIO_EXTISS3中配置) */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOA, GPIO_PIN_SOURCE_15);

    /* 初始化EXTI引脚，设置为中断模式，下降沿触发 */
    exti_init(WK_UP_EXTI_LINE, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_init(KEY0_EXTI_LINE, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_init(KEY1_EXTI_LINE, EXTI_INTERRUPT, EXTI_TRIG_FALLING);

    /* 使能EXTI中断，配置NVIC优先级 */
    /* EXTI0中断 */
    nvic_priority_group_set(NVIC_PRIGROUP_PRE1_SUB3);
    nvic_irq_enable(EXTI0_IRQn, 2, 2);

    /* EXTI10_15中断（包含EXTI13和EXTI15） */
    nvic_irq_enable(EXTI10_15_IRQn, 2, 1);
}
