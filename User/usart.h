#ifndef __USART_H
#define __USART_H

#include <stdint.h>

void usart0_init(uint32_t baudrate);
int usart0_send(const uint8_t *buf, uint32_t len);
int usart0_getchar_nonblock(uint8_t *c);

void usart1_init(uint32_t baudrate);
int usart1_send(const uint8_t *buf, uint32_t len);
int usart1_getchar_nonblock(uint8_t *c);

#endif // __USART_H
