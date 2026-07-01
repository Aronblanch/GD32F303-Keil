#ifndef EXTI_H
#define EXTI_H

#include "gd32f30x.h"

/* 按键连接的GPIO端口和引脚定义 */
#define KEY0_PIN GPIO_PIN_13 /* PA13 */
#define KEY1_PIN GPIO_PIN_15 /* PA15 */
#define WK_UP_PIN GPIO_PIN_0 /* PA0 */

#define KEY0_INPUT_PORT GPIOA
#define KEY1_INPUT_PORT GPIOA
#define WK_UP_INPUT_PORT GPIOA

/* LED连接的GPIO端口和引脚定义 */
#define LED0_PIN GPIO_PIN_8 /* PA8 */
#define LED1_PIN GPIO_PIN_2 /* PD2 */
#define LED0_OUTPUT_PORT GPIOA
#define LED1_OUTPUT_PORT GPIOD

/* EXTI中断线 */
#define KEY0_EXTI_LINE EXTI_13 /* PA13对应EXTI 13 */
#define KEY1_EXTI_LINE EXTI_15 /* PA15对应EXTI 15 */
#define WK_UP_EXTI_LINE EXTI_0 /* PA0对应EXTI 0 */

/* 函数声明 */
void exti_button_init(void);

#endif /* EXTI_H */
