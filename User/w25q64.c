#include "w25q64.h"
#include "delay.h"

/* SPI0 引脚配置 */
#define SPI0_PORT GPIOA
#define SPI0_PIN_SCK GPIO_PIN_5
#define SPI0_PIN_MISO GPIO_PIN_6
#define SPI0_PIN_MOSI GPIO_PIN_7
#define SPI0_GPIO_CLK RCU_GPIOA
#define SPI0_CLK RCU_SPI0

static void spi0_init_config(void)
{
    spi_parameter_struct spi_init_struct;

    /* 使能 GPIO 和 SPI 时钟 */
    rcu_periph_clock_enable(W25Q64_CS_CLK);
    rcu_periph_clock_enable(SPI0_GPIO_CLK);
    rcu_periph_clock_enable(SPI0_CLK);
    rcu_periph_clock_enable(RCU_AF);

    /* 配置 CS引脚 (PA2) */
    gpio_init(W25Q64_CS_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, W25Q64_CS_PIN);
    W25Q64_CS_HIGH();

    /* 配置 SPI0 引脚 */
    /* SCK (PA5), MOSI (PA7) - 复用推挽输出 */
    gpio_init(SPI0_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, SPI0_PIN_SCK | SPI0_PIN_MOSI);
    /* MISO (PA6) - 浮空输入或下拉/上拉 */
    gpio_init(SPI0_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, SPI0_PIN_MISO);

    /* SPI参数配置: 模式0或3均可 (CPOL=0, CPHA=0 / CPOL=1, CPHA=1)
       此处按普遍习惯使用 CPOL=1, CPHA=1 */
    spi_struct_para_init(&spi_init_struct);
    spi_init_struct.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.device_mode = SPI_MASTER;
    spi_init_struct.frame_size = SPI_FRAMESIZE_8BIT;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_HIGH_PH_2EDGE;
    spi_init_struct.nss = SPI_NSS_SOFT;
    spi_init_struct.prescale = SPI_PSC_4; /* SPI_CLK速度，可根据需要调整 */
    spi_init_struct.endian = SPI_ENDIAN_MSB;
    spi_init(SPI0, &spi_init_struct);

    spi_enable(SPI0);
}

static uint8_t spi0_read_write_byte(uint8_t tx_data)
{
    /* 等待发送缓冲为空 */
    while (RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_TBE))
        ;
    spi_i2s_data_transmit(SPI0, tx_data);

    /* 等待接收缓冲非空 */
    while (RESET == spi_i2s_flag_get(SPI0, SPI_FLAG_RBNE))
        ;
    return spi_i2s_data_receive(SPI0);
}

void w25q64_init(void)
{
    spi0_init_config();
}

static void w25q64_write_enable(void)
{
    W25Q64_CS_LOW();
    spi0_read_write_byte(W25Q64_WRITE_ENABLE);
    W25Q64_CS_HIGH();
}

static void w25q64_wait_busy(void)
{
    uint8_t status = 0;
    W25Q64_CS_LOW();
    spi0_read_write_byte(W25Q64_READ_STATUS_REG1);
    do
    {
        status = spi0_read_write_byte(0xFF);
    } while ((status & 0x01) == 0x01); /* BUSY=1表示忙 */
    W25Q64_CS_HIGH();
}

uint32_t w25q64_read_id(void)
{
    uint32_t temp = 0;

    W25Q64_CS_LOW();
    spi0_read_write_byte(W25Q64_JEDEC_ID);
    temp |= (spi0_read_write_byte(0xFF) << 16);
    temp |= (spi0_read_write_byte(0xFF) << 8);
    temp |= spi0_read_write_byte(0xFF);
    W25Q64_CS_HIGH();

    return temp;
}

void w25q64_erase_chip(void)
{
    w25q64_write_enable();
    w25q64_wait_busy();

    W25Q64_CS_LOW();
    spi0_read_write_byte(W25Q64_CHIP_ERASE);
    W25Q64_CS_HIGH();

    w25q64_wait_busy();
}

/* 连续读取任意字节数据 */
void w25q64_read(uint8_t *buffer, uint32_t read_addr, uint16_t num_byte_to_read)
{
    w25q64_wait_busy();

    W25Q64_CS_LOW();

    spi0_read_write_byte(W25Q64_READ_DATA);
    spi0_read_write_byte((uint8_t)((read_addr) >> 16));
    spi0_read_write_byte((uint8_t)((read_addr) >> 8));
    spi0_read_write_byte((uint8_t)read_addr);

    for (uint16_t i = 0; i < num_byte_to_read; i++)
    {
        buffer[i] = spi0_read_write_byte(0xFF);
    }

    W25Q64_CS_HIGH();
}

/* 页编程 (只能在256字节的页内写，此实现假定不会跨页写满) */
void w25q64_write(uint8_t *buffer, uint32_t write_addr, uint16_t num_byte_to_write)
{
    // 确保写入前擦除过！并且不能跨越256字节边界。
    w25q64_write_enable();
    w25q64_wait_busy();

    W25Q64_CS_LOW();

    spi0_read_write_byte(W25Q64_PAGE_PROGRAM);
    spi0_read_write_byte((uint8_t)((write_addr) >> 16));
    spi0_read_write_byte((uint8_t)((write_addr) >> 8));
    spi0_read_write_byte((uint8_t)write_addr);

    for (uint16_t i = 0; i < num_byte_to_write; i++)
    {
        spi0_read_write_byte(buffer[i]);
    }

    W25Q64_CS_HIGH();

    w25q64_wait_busy();
}