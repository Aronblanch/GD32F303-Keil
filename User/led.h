#ifndef LED_H
#define LED_H

#include "gd32f30x.h"

/* LED???? */
#define LED0_PORT GPIOA
#define LED0_PIN GPIO_PIN_8
#define LED1_PORT GPIOD
#define LED1_PIN GPIO_PIN_2

void led_init(void);
void led0_set(uint8_t on);
void led1_set(uint8_t on);

#endif /* LED_H */
