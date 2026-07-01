#ifndef TIMER_H
#define TIMER_H

#include "gd32f30x.h"

/* TIMER2更新标志：ISR置1，主循环清0处理 */
extern volatile uint8_t timer2_update_flag;

void timer2_init(void);
void timer0_pwm_init(void);
void timer5_dac_init(void);

#endif /* TIMER_H */
