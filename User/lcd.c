#include "lcd.h"
#include "image.h"
#include "delay.h"

/* ===== 内部函数 ===== */
static void lcd_gpio_init(void);

/**
 * @brief  LCD GPIO初始化
 *         PB0-PB15: 数据线, 推挽输出50MHz
 *         PC5(RST), PC6(RD), PC7(WR), PC8(RS), PC9(CS), PC10(BL): 推挽输出50MHz
 *         默认状态: CS高, RD高, WR高, RST高, 背光关
 */
static void lcd_gpio_init(void)
{
    /* 使能GPIO时钟 */
    rcu_periph_clock_enable(LCD_DATA_RCU);
    rcu_periph_clock_enable(LCD_CTRL_RCU);

    /* 禁用JTAG, 保留SWD, 释放PB3/PB4供数据总线使用 */
    rcu_periph_clock_enable(RCU_AF);
    gpio_pin_remap_config(GPIO_SWJ_SWDPENABLE_REMAP, ENABLE);

    /* PB0-PB15: 推挽输出50MHz */
    gpio_init(LCD_DATA_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ,
              GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                  GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 |
                  GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 |
                  GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15);

    /* PC5/6/7/8/9/10: 推挽输出50MHz */
    gpio_init(LCD_CTRL_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ,
              LCD_RST_PIN | LCD_RD_PIN | LCD_WR_PIN |
                  LCD_RS_PIN | LCD_CS_PIN | LCD_BL_PIN);

    /* 默认状态 */
    LCD_CS_SET();  /* CS高 - 未选中 */
    LCD_RD_SET();  /* RD高 */
    LCD_WR_SET();  /* WR高 */
    LCD_RST_SET(); /* RST高 */
    LCD_BL_OFF();  /* 背光关 */
}

/**
 * @brief  8080并口写命令
 * @param  cmd: 16位命令值
 */
void lcd_write_cmd(uint16_t cmd)
{
    LCD_CS_CLR(); /* 片选有效 */
    LCD_RS_CLR(); /* RS低 = 命令 */
    LCD_DATA_WRITE(cmd);
    LCD_WR_CLR(); /* 写使能 */
    LCD_WR_SET(); /* 写完成 */
    LCD_CS_SET(); /* 片选释放 */
}

/**
 * @brief  8080并口写数据
 * @param  data: 16位数据值
 */
void lcd_write_data(uint16_t data)
{
    LCD_CS_CLR(); /* 片选有效 */
    LCD_RS_SET(); /* RS高 = 数据 */
    LCD_DATA_WRITE(data);
    LCD_WR_CLR(); /* 写使能 */
    LCD_WR_SET(); /* 写完成 */
    LCD_CS_SET(); /* 片选释放 */
}

/**
 * @brief  连续写16位数据(不操作CS, 用于批量写入性能优化)
 *         当前LCD模块为16-bit并口模式: 一次WR脉冲写入完整16-bit RGB565
 *         无需拆分为高字节+低字节两次写入
 * @param  data: 16位数据值(RGB565)
 */
void lcd_write_data_16bit(uint16_t data)
{
    LCD_DATA_WRITE(data);
    LCD_WR_CLR();
    LCD_WR_SET();
}

/**
 * @brief  8080并口读数据
 * @retval 读取的16位数据
 */
uint16_t lcd_read_data(void)
{
    uint16_t data;

    /* PB0-PB15切换为浮空输入 */
    gpio_init(LCD_DATA_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ,
              GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                  GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 |
                  GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 |
                  GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15);

    LCD_CS_CLR(); /* 片选有效 */
    LCD_RS_SET(); /* RS高 = 数据 */
    LCD_RD_CLR(); /* 读使能 */
    delay_us(1);  /* 等待数据稳定 */
    data = LCD_DATA_READ();
    LCD_RD_SET(); /* 读完成 */
    LCD_CS_SET(); /* 片选释放 */

    /* PB0-PB15切回推挽输出 */
    gpio_init(LCD_DATA_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ,
              GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                  GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 |
                  GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 |
                  GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15);

    return data;
}

/**
 * @brief  LCD完整初始化
 *         GPIO初始化 → 硬件复位 → ST7789寄存器配置 → 开背光
 */
void lcd_init(void)
{
    lcd_gpio_init();

    /* 硬件复位 */
    LCD_RST_CLR();
    delay_ms(20);
    LCD_RST_SET();
    delay_ms(120);

    /* Sleep Out */
    lcd_write_cmd(0x11);
    delay_ms(120);

    /* Memory Access Control: 正常方向 */
    lcd_write_cmd(0x36);
    lcd_write_data(0x00);

    /* Pixel Format: 16bit RGB565 */
    lcd_write_cmd(0x3A);
    lcd_write_data(0x55);

    /* Display Inversion On: 当前LCD模块不需要反转，注释掉
       开启INVON会导致所有颜色取反: RED→CYAN, GREEN→MAGENTA, BLUE→YELLOW, BLACK→WHITE */
    /* lcd_write_cmd(0x21); */

    /* Porch Setting */
    lcd_write_cmd(0xB2);
    lcd_write_data(0x0C);
    lcd_write_data(0x0C);
    lcd_write_data(0x00);
    lcd_write_data(0x33);
    lcd_write_data(0x33);

    /* Gate Control */
    lcd_write_cmd(0xB7);
    lcd_write_data(0x35);

    /* VCOM Setting */
    lcd_write_cmd(0xBB);
    lcd_write_data(0x19);

    /* LCM Control */
    lcd_write_cmd(0xC0);
    lcd_write_data(0x2C);

    /* VDV/VRH Enable */
    lcd_write_cmd(0xC2);
    lcd_write_data(0x01);

    /* VRH Set */
    lcd_write_cmd(0xC3);
    lcd_write_data(0x12);

    /* VDV Set */
    lcd_write_cmd(0xC4);
    lcd_write_data(0x20);

    /* Frame Rate: 60Hz */
    lcd_write_cmd(0xC6);
    lcd_write_data(0x0F);

    /* Power Control */
    lcd_write_cmd(0xD0);
    lcd_write_data(0xA4);
    lcd_write_data(0xA1);

    /* Positive Gamma Correction */
    lcd_write_cmd(0xE0);
    lcd_write_data(0xD0);
    lcd_write_data(0x04);
    lcd_write_data(0x0D);
    lcd_write_data(0x11);
    lcd_write_data(0x13);
    lcd_write_data(0x2B);
    lcd_write_data(0x3F);
    lcd_write_data(0x54);
    lcd_write_data(0x4C);
    lcd_write_data(0x18);
    lcd_write_data(0x0D);
    lcd_write_data(0x0B);
    lcd_write_data(0x1F);
    lcd_write_data(0x23);

    /* Negative Gamma Correction */
    lcd_write_cmd(0xE1);
    lcd_write_data(0xD0);
    lcd_write_data(0x04);
    lcd_write_data(0x0C);
    lcd_write_data(0x11);
    lcd_write_data(0x13);
    lcd_write_data(0x2C);
    lcd_write_data(0x3F);
    lcd_write_data(0x44);
    lcd_write_data(0x51);
    lcd_write_data(0x2F);
    lcd_write_data(0x1F);
    lcd_write_data(0x1F);
    lcd_write_data(0x20);
    lcd_write_data(0x23);

    /* Display ON */
    lcd_write_cmd(0x29);

    /* 开启背光 */
    LCD_BL_ON();
}

/**
 * @brief  设置显示窗口
 * @param  x_start: 起始列
 * @param  y_start: 起始行
 * @param  x_end:   结束列
 * @param  y_end:   结束行
 */
void lcd_set_window(uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end)
{
    /* Column Address Set */
    lcd_write_cmd(0x2A);
    lcd_write_data(x_start >> 8);
    lcd_write_data(x_start & 0xFF);
    lcd_write_data(x_end >> 8);
    lcd_write_data(x_end & 0xFF);

    /* Row Address Set */
    lcd_write_cmd(0x2B);
    lcd_write_data(y_start >> 8);
    lcd_write_data(y_start & 0xFF);
    lcd_write_data(y_end >> 8);
    lcd_write_data(y_end & 0xFF);

    /* Memory Write */
    lcd_write_cmd(0x2C);
}

/**
 * @brief  全屏清屏
 * @param  color: RGB565颜色值
 */
void lcd_clear(uint16_t color)
{
    uint32_t i;
    uint32_t total = (uint32_t)LCD_WIDTH * LCD_HEIGHT;

    lcd_set_window(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);

    LCD_CS_CLR();
    LCD_RS_SET();
    for (i = 0; i < total; i++)
    {
        lcd_write_data_16bit(color);
    }
    LCD_CS_SET();
}

/**
 * @brief  画单个像素点
 * @param  x: 列坐标
 * @param  y: 行坐标
 * @param  color: RGB565颜色值
 */
void lcd_draw_point(uint16_t x, uint16_t y, uint16_t color)
{
    lcd_set_window(x, y, x, y);
    LCD_CS_CLR();
    LCD_RS_SET();
    lcd_write_data_16bit(color);
    LCD_CS_SET();
}

/**
 * @brief  区域填充颜色
 * @param  x_start: 起始列
 * @param  y_start: 起始行
 * @param  x_end:   结束列
 * @param  y_end:   结束行
 * @param  color:   RGB565颜色值
 */
void lcd_fill(uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end, uint16_t color)
{
    uint32_t i;
    uint32_t total = (uint32_t)(x_end - x_start + 1) * (y_end - y_start + 1);

    lcd_set_window(x_start, y_start, x_end, y_end);

    LCD_CS_CLR();
    LCD_RS_SET();
    for (i = 0; i < total; i++)
    {
        lcd_write_data_16bit(color);
    }
    LCD_CS_SET();
}

/**
 * @brief  读取LCD ID
 * @retval LCD ID值
 */
uint16_t lcd_read_id(void)
{
    uint16_t id = 0;
    uint16_t data;

    lcd_write_cmd(0x04);

    /* 第1次读: 制造商ID (dummy read) */
    data = lcd_read_data();
    id = data;

    /* 第2次读: 驱动版本 */
    data = lcd_read_data();
    id = (id << 8) | data;

    /* 第3次读: 显示ID */
    data = lcd_read_data();
    id = (id << 8) | data;

    return id;
}

/* ===== 矢量图形绘制函数 ===== */

/**
 * @brief  Bresenham直线算法
 *         支持任意方向（8个象限）
 */
void lcd_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    int16_t dx, dy, sx, sy, err, e2;

    dx = (x0 < x1) ? (int16_t)(x1 - x0) : (int16_t)(x0 - x1);
    dy = (y0 < y1) ? (int16_t)(y1 - y0) : (int16_t)(y0 - y1);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    while (1)
    {
        lcd_draw_point(x0, y0, color);
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 > -dy)
        {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}

/**
 * @brief  绘制矩形轮廓
 */
void lcd_draw_rect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    lcd_draw_line(x1, y1, x2, y1, color);
    lcd_draw_line(x2, y1, x2, y2, color);
    lcd_draw_line(x2, y2, x1, y2, color);
    lcd_draw_line(x1, y2, x1, y1, color);
}

/**
 * @brief  填充矩形
 */
void lcd_fill_rect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint16_t tmp;
    if (x1 > x2)
    {
        tmp = x1;
        x1 = x2;
        x2 = tmp;
    }
    if (y1 > y2)
    {
        tmp = y1;
        y1 = y2;
        y2 = tmp;
    }
    lcd_fill(x1, y1, x2, y2, color);
}

/**
 * @brief  中点Bresenham圆算法 — 绘制圆轮廓
 */
void lcd_draw_circle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color)
{
    int16_t x = 0;
    int16_t y = r;
    int16_t d = 1 - (int16_t)r;

    while (x <= y)
    {
        lcd_draw_point(x0 + x, y0 + y, color);
        lcd_draw_point(x0 - x, y0 + y, color);
        lcd_draw_point(x0 + x, y0 - y, color);
        lcd_draw_point(x0 - x, y0 - y, color);
        lcd_draw_point(x0 + y, y0 + x, color);
        lcd_draw_point(x0 - y, y0 + x, color);
        lcd_draw_point(x0 + y, y0 - x, color);
        lcd_draw_point(x0 - y, y0 - x, color);

        if (d < 0)
        {
            d += 2 * x + 3;
        }
        else
        {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

/**
 * @brief  填充圆 — 逐水平线扫描填充
 */
void lcd_fill_circle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color)
{
    int16_t x = 0;
    int16_t y = r;
    int16_t d = 1 - (int16_t)r;

    while (x <= y)
    {
        /* 画水平线：上下对称 */
        lcd_fill(x0 - x, y0 - y, x0 + x, y0 - y, color);
        lcd_fill(x0 - x, y0 + y, x0 + x, y0 + y, color);
        lcd_fill(x0 - y, y0 - x, x0 + y, y0 - x, color);
        lcd_fill(x0 - y, y0 + x, x0 + y, y0 + x, color);

        if (d < 0)
        {
            d += 2 * x + 3;
        }
        else
        {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

/**
 * @brief  绘制三角形轮廓
 */
void lcd_draw_triangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    lcd_draw_line(x0, y0, x1, y1, color);
    lcd_draw_line(x1, y1, x2, y2, color);
    lcd_draw_line(x2, y2, x0, y0, color);
}

/**
 * @brief  填充三角形 — DDA扫描线算法
 *         将三角形按Y分成上下两半, 每条扫描线用DDA插值求边界, 水平填充
 */
void lcd_fill_triangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    int16_t x[3] = {(int16_t)x0, (int16_t)x1, (int16_t)x2};
    int16_t y[3] = {(int16_t)y0, (int16_t)y1, (int16_t)y2};
    int16_t t;

    /* 按Y升序排序顶点 */
    if (y[0] > y[1])
    {
        t = x[0];
        x[0] = x[1];
        x[1] = t;
        t = y[0];
        y[0] = y[1];
        y[1] = t;
    }
    if (y[0] > y[2])
    {
        t = x[0];
        x[0] = x[2];
        x[2] = t;
        t = y[0];
        y[0] = y[2];
        y[2] = t;
    }
    if (y[1] > y[2])
    {
        t = x[1];
        x[1] = x[2];
        x[2] = t;
        t = y[1];
        y[1] = y[2];
        y[2] = t;
    }

    if (y[0] == y[2])
        return; /* 退化三角形 */

    /* 边的固定点斜率 (Q8.8格式, 乘以256) */
    int16_t dy01 = y[1] - y[0];
    int16_t dy02 = y[2] - y[0];
    int16_t dy12 = y[2] - y[1];

    int32_t dx01 = 0, dx02 = 0, dx12 = 0;
    if (dy01 > 0)
        dx01 = ((int32_t)(x[1] - x[0]) << 8) / dy01;
    if (dy02 > 0)
        dx02 = ((int32_t)(x[2] - x[0]) << 8) / dy02;
    if (dy12 > 0)
        dx12 = ((int32_t)(x[2] - x[1]) << 8) / dy12;

    int32_t xa = (int32_t)x[0] << 8;
    int32_t xb = (int32_t)x[0] << 8;
    int16_t yy;

    /* 上半区: y[0] → y[1] */
    for (yy = y[0]; yy < y[1]; yy++)
    {
        int16_t l = (int16_t)(xa >> 8);
        int16_t r = (int16_t)(xb >> 8);
        if (l > r)
        {
            t = l;
            l = r;
            r = t;
        }
        lcd_fill((uint16_t)l, (uint16_t)yy, (uint16_t)r, (uint16_t)yy, color);
        xa += dx01;
        xb += dx02;
    }

    /* 下半区: y[1] → y[2] */
    xa = (int32_t)x[1] << 8;
    for (yy = y[1]; yy <= y[2]; yy++)
    {
        int16_t l = (int16_t)(xa >> 8);
        int16_t r = (int16_t)(xb >> 8);
        if (l > r)
        {
            t = l;
            l = r;
            r = t;
        }
        lcd_fill((uint16_t)l, (uint16_t)yy, (uint16_t)r, (uint16_t)yy, color);
        xa += dx12;
        xb += dx02;
    }
}

/**
 * @brief 在LCD指定位置显示240x320图片(全屏)
 * @param x 起始列坐标
 * @param y 起始行坐标
 * @note 图片数据来自gImage_1, 8字节头 + RGB565像素
 */

/**
 * @brief 显示16x16汉字/全角字符
 */
void lcd_show_char_16x16(uint16_t x, uint16_t y, const uint8_t *bitmap, uint16_t color)
{
    uint8_t row, col;
    for (row = 0; row < 16; row++)
    {
        for (col = 0; col < 16; col++)
        {
            uint8_t byte_idx = col / 8;
            uint8_t bit_pos = (col % 8);
            if (bitmap[row * 2 + byte_idx] & (1 << bit_pos))
            {
                lcd_draw_point(x + col, y + row, color);
            }
        }
    }
}

/**
 * @brief 显示8x16英文字母/数字/半角字符
 */
void lcd_show_char_8x16(uint16_t x, uint16_t y, const uint8_t *bitmap, uint16_t color)
{
    uint8_t row, col;
    for (row = 0; row < 16; row++)
    {
        for (col = 0; col < 8; col++)
        {
            if (bitmap[row] & (1 << col))
            {
                lcd_draw_point(x + col, y + row, color);
            }
        }
    }
}

void lcd_show_image(uint16_t x, uint16_t y)
{
    uint32_t i;
    uint32_t total;
    uint16_t w, h;
    const uint8_t *p = gImage_1;

    /* 解析8字节头: 宽度/高度都是低字节在前(小端序) */
    w = p[2] | ((uint16_t)p[3] << 8);
    h = p[4] | ((uint16_t)p[5] << 8);
    total = (uint32_t)w * h;

    /* 像素数据从偏移8开始, 低字节在前 */
    p += 8;
    lcd_set_window(x, y, x + w - 1, y + h - 1);
    LCD_CS_CLR();
    LCD_RS_SET();
    for (i = 0; i < total; i++)
    {
        uint16_t color = ((uint16_t)p[1] << 8) | p[0];
        lcd_write_data_16bit(color);
        p += 2;
    }
    LCD_CS_SET();
}


