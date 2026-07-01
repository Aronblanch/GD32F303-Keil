#ifndef __DAC_H
#define __DAC_H

#include "gd32f30x.h"

/*
 * dac_dma_init
 * 初始化 DAC0（PA4 输出）：
 *   - 触发源: TIMER5 TRGO（更新事件，1kHz）
 *   - DMA0 CH2 循环搬运 g_adc_val → DAC0_R12DH
 */
void dac_dma_init(void);

/* Read back DAC0's 12-bit right-aligned holding register for DMA-path debug. */
uint16_t dac0_shadow_value_get(void);

#endif /* __DAC_H */
