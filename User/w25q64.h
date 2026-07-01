#ifndef __W25Q64_H
#define __W25Q64_H

#include "gd32f30x.h"

/* W25Q64 CS引脚配置 */
#define W25Q64_CS_PORT GPIOA
#define W25Q64_CS_PIN GPIO_PIN_2
#define W25Q64_CS_CLK RCU_GPIOA

/* CS控制宏 */
#define W25Q64_CS_LOW() gpio_bit_reset(W25Q64_CS_PORT, W25Q64_CS_PIN)
#define W25Q64_CS_HIGH() gpio_bit_set(W25Q64_CS_PORT, W25Q64_CS_PIN)

/* W25Q64指令 */
#define W25Q64_WRITE_ENABLE 0x06
#define W25Q64_WRITE_DISABLE 0x04
#define W25Q64_READ_STATUS_REG1 0x05
#define W25Q64_READ_DATA 0x03
#define W25Q64_PAGE_PROGRAM 0x02
#define W25Q64_CHIP_ERASE 0xC7
#define W25Q64_JEDEC_ID 0x9F

/* W25Q64函数声明 */
void w25q64_init(void);
uint32_t w25q64_read_id(void);
void w25q64_read(uint8_t *buffer, uint32_t read_addr, uint16_t num_byte_to_read);
void w25q64_write(uint8_t *buffer, uint32_t write_addr, uint16_t num_byte_to_write);
void w25q64_erase_chip(void);

#endif /* __W25Q64_H */
