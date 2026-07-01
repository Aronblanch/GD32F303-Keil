#include "adc.h"
#include "gd32f30x_adc.h"
#include "gd32f30x_dma.h"
#include "gd32f30x_gpio.h"
#include "gd32f30x_rcu.h"

/* DMA0 CH0 循环写入，主循环/DAC DMA 只读 */
volatile uint16_t g_adc_val = 0U;

/*
 * adc_dma_init
 * ADC0 CH14 (PC4) 连续转换，每次 EOC 产生 DMA0 CH0 请求，
 * DMA 将 ADC_RDATA 搬到 g_adc_val（1元素循环，不经过 CPU）。
 *
 * ADC 时钟: APB2(120MHz) / 12 = 10MHz
 * 采样时间: 55.5 cycles → 转换时间 ≈ (55.5+12.5)/10MHz = 6.8 us
 */
void adc_dma_init(void)
{
    dma_parameter_struct dma_init_struct;

    /* ---- 时钟 ---- */
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_ADC0);
    rcu_periph_clock_enable(RCU_DMA0);
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV12);

    /* ---- GPIO: PC4 模拟输入 ---- */
    gpio_init(GPIOC, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_4);

    /* ---- DMA0 CH0: ADC_RDATA → g_adc_val，循环 ---- */
    dma_deinit(DMA0, DMA_CH0);
    dma_struct_para_init(&dma_init_struct);

    dma_init_struct.periph_addr  = (uint32_t)(ADC0 + 0x4CU); /* ADC_RDATA */
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_16BIT;
    dma_init_struct.periph_inc   = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.memory_addr  = (uint32_t)(&g_adc_val);
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_16BIT;
    dma_init_struct.memory_inc   = DMA_MEMORY_INCREASE_DISABLE;
    dma_init_struct.direction    = DMA_PERIPHERAL_TO_MEMORY;
    dma_init_struct.number       = 1U;
    dma_init_struct.priority     = DMA_PRIORITY_HIGH;
    dma_init(DMA0, DMA_CH0, &dma_init_struct);

    dma_circulation_enable(DMA0, DMA_CH0);
    dma_channel_enable(DMA0, DMA_CH0);

    /* ---- ADC 配置 ---- */
    adc_deinit(ADC0);
    adc_mode_config(ADC_MODE_FREE);
    adc_special_function_config(ADC0, ADC_SCAN_MODE,       DISABLE);
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, ENABLE);  /* 连续转换 */
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 1U);

    adc_regular_channel_config(ADC0, 0U, ADC_CHANNEL_14, ADC_SAMPLETIME_55POINT5);

    /* 软件触发（连续模式下只需触发一次） */
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL,
                                       ADC0_1_2_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);

    /* 使能 ADC 并校准（DMA 模式在校准完成后再开启）*/
    adc_enable(ADC0);

    {
        volatile uint32_t i;
        for (i = 0U; i < 1000U; i++) {}
    }
    adc_calibration_enable(ADC0);

    /* 校准完成后再使能 DMA，然后触发连续转换 */
    adc_dma_mode_enable(ADC0);
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
}
