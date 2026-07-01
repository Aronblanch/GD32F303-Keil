#ifndef __ADC_H
#define __ADC_H

#include "gd32f30x.h"

/* ADC0 CH14 最新采样值，由 DMA0 CH0 循环写入，主循环只读 */
extern volatile uint16_t g_adc_val;

void adc_dma_init(void);

#endif /* __ADC_H */
