#include "timer.h"
#include "gd32f30x_timer.h"
#include "gd32f30x_rcu.h"
#include "gd32f30x_misc.h"
#include "gd32f30x_gpio.h"

/* TIMER2更新标志：在TIMER2_IRQHandler中置1，主循环中清0并处理 */
volatile uint8_t timer2_update_flag = 0;

/**
 * @brief   初始化TIMER2，配置为500ms更新中断
 *          系统时钟120MHz，TIMER2挂APB1(分频系数2)，
 *          故TIMER2时钟 = 120MHz
 *          PSC = 11999 -> 120MHz / 12000 = 10kHz
 *          CAR = 4999  -> 10kHz / 5000 = 2Hz = 500ms
 * @param   无
 * @retval  无
 */
void timer2_init(void)
{
    timer_parameter_struct timer_initpara;

    /* 使能TIMER2时钟 */
    rcu_periph_clock_enable(RCU_TIMER2);

    /* 复位TIMER2 */
    timer_deinit(TIMER2);

    /* 配置TIMER2参数 */
    timer_initpara.prescaler = 11999; /* 120MHz / 12000 = 10kHz */
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 4999; /* 10kHz / 5000 = 2Hz = 500ms */
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER2, &timer_initpara);

    /* 使能更新中断 */
    timer_interrupt_enable(TIMER2, TIMER_INT_UP);

    /* 配置NVIC，抢占优先级1，子优先级0 */
    nvic_irq_enable(TIMER2_IRQn, 1, 0);

    /* 启动TIMER2 */
    timer_enable(TIMER2);
}

/**
 * @brief   初始化TIMER0 CH0，配置为1kHz PWM输出至PA8（LED0）
 *          系统时钟120MHz
 *          PSC = 119  -> 120MHz / 120 = 1MHz 计数时钟
 *          ARR = 999  -> 1MHz / 1000 = 1kHz PWM频率
 *          占空比 = CH0CV / 1000 * 100%
 * @param   无
 * @retval  无
 */
void timer0_pwm_init(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct ocpara;

    /* 使能GPIOA和TIMER0时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_TIMER0);

    /* PA8配置为复用推挽输出（TIMER0 CH0默认映射） */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_8);

    /* 复位TIMER0 */
    timer_deinit(TIMER0);

    /* 配置TIMER0参数：1kHz PWM */
    timer_initpara.prescaler = 119; /* 120MHz / 120 = 1MHz */
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 999; /* 1MHz / 1000 = 1kHz */
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER0, &timer_initpara);

    /* 配置CH0输出参数 */
    timer_channel_output_struct_para_init(&ocpara);
    ocpara.outputstate = TIMER_CCX_ENABLE;
    ocpara.outputnstate = TIMER_CCXN_DISABLE;
    ocpara.ocpolarity = TIMER_OC_POLARITY_HIGH;
    ocpara.ocnpolarity = TIMER_OCN_POLARITY_HIGH;
    ocpara.ocidlestate = TIMER_OC_IDLE_STATE_LOW;
    ocpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    timer_channel_output_config(TIMER0, TIMER_CH_0, &ocpara);

    /* PWM0模式：计数值 < CH0CV时输出有效电平 */
    timer_channel_output_mode_config(TIMER0, TIMER_CH_0, TIMER_OC_MODE_PWM0);

    /* 初始占空比0 */
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, 0);

    /* 使能ARR影子寄存器 */
    timer_auto_reload_shadow_enable(TIMER0);

    /* 高级定时器必须使能主输出，否则CH0无波形 */
    timer_primary_output_config(TIMER0, ENABLE);

    /* 启动TIMER0 */
    timer_enable(TIMER0);
}

/**
 * @brief   初始化TIMER5，配置为1kHz TRGO输出，用于触发DAC
 *          TIMER5 是基本定时器（无输出通道），专为 DAC/DMA 触发设计。
 *          系统时钟120MHz，TIMER5挂APB1（分频系数2），
 *          TIMER5时钟 = 120MHz（APB1分频≠1时乘2）
 *          PSC = 119 → 计数时钟 = 1MHz
 *          ARR = 999 → 更新频率 = 1kHz（1ms 触发一次 DAC）
 *          TRGO 源 = 更新事件
 * @param   无
 * @retval  无
 */
void timer5_dac_init(void)
{
    timer_parameter_struct timer_initpara;

    /* 使能TIMER5时钟 */
    rcu_periph_clock_enable(RCU_TIMER5);

    timer_deinit(TIMER5);

    timer_initpara.prescaler = 119U; /* 120MHz / 120 = 1MHz */
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 999U; /* 1MHz / 1000 = 1kHz */
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0U;
    timer_init(TIMER5, &timer_initpara);

    /* TRGO = 更新事件，驱动 DAC DMA 请求 */
    timer_master_output_trigger_source_select(TIMER5, TIMER_TRI_OUT_SRC_UPDATE);

    /* TIMER5 不需要中断，只靠 TRGO 触发 DAC */
    timer_enable(TIMER5);
}
