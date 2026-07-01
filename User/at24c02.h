#ifndef __AT24C02_H
#define __AT24C02_H

#include "gd32f30x.h"

#define AT24C02_PAGE_SIZE 8U
#define AT24C02_SIZE      256U

void at24c02_init(void);
uint8_t at24c02_write_byte(uint8_t addr, uint8_t data);
uint8_t at24c02_read_byte(uint8_t addr, uint8_t *data);
uint8_t at24c02_write_buffer(uint8_t addr, const uint8_t *buf, uint16_t len);
uint8_t at24c02_read_buffer(uint8_t addr, uint8_t *buf, uint16_t len);

#endif
