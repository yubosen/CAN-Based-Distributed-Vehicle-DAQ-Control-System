/**
 * @file    touch_xpt2046.c
 * @brief   XPT2046 电阻触摸屏驱动（软件模拟 SPI）
 *
 * 移植自正点原子探索者例程 HARDWARE/TOUCH/touch.c（V1.2），
 * 仅保留电阻屏 XPT2046 部分，去除电容屏/EEPROM/校准 UI 依赖，
 * 使用 STM32 HAL 库 + 简化线性校准，适配 LVGL（lv_port_indev.c）。
 *
 * 校准说明：
 *  电阻屏每次按压读回的是 ADC 原始值(0~4095)，必须线性映射到
 *  屏幕坐标(320x240)。本文件提供默认校准参数（s_xfac/s_yfac/
 *  s_xoff/s_yoff 与方向标志），首次上电如坐标偏移/反向，可通过
 *  串口打印 xpt2046_read_raw() 的原始值范围，再调用
 *  xpt2046_set_cal() / xpt2046_set_dir() 修正，或直接改下方默认值。
 */

#include "stm32f4xx_hal.h"
#include "touch_xpt2046.h"

/*================ 引脚定义（探索者板，正点原子例程 touch.h） ================*/
#define TP_PEN_PORT   GPIOB
#define TP_PEN_PIN    GPIO_PIN_1    /* T_PEN  输入，低=按下 */
#define TP_DOUT_PORT  GPIOB
#define TP_DOUT_PIN   GPIO_PIN_2    /* T_MISO 输入 */
#define TP_TDIN_PORT  GPIOF
#define TP_TDIN_PIN   GPIO_PIN_11   /* T_MOSI 输出 */
#define TP_TCLK_PORT  GPIOB
#define TP_TCLK_PIN   GPIO_PIN_0    /* T_SCK  输出 */
#define TP_TCS_PORT   GPIOC
#define TP_TCS_PIN    GPIO_PIN_13   /* T_CS   输出，低有效 */

/*================ 采样参数 ================*/
#define TP_READ_TIMES 5             /* 每次读取采样次数 */
#define TP_LOST_VAL   1             /* 排序后丢弃的高/低值个数 */
#define TP_ERR_RANGE  50            /* 前后两次采样允许偏差 */

/*================ 默认校准参数（2.8 寸 320x240 横屏起始值，可调） ================*/
static float    s_xfac = 0.0914f;   /* 原始X -> 屏幕X 比例 */
static float    s_yfac = 0.0686f;   /* 原始Y -> 屏幕Y 比例 */
static float    s_xoff = -28.0f;    /* X 偏移 */
static float    s_yoff = -16.0f;    /* Y 偏移 */
static uint8_t  s_swap = 1;         /* 1=交换X/Y（横屏常见），0=不交换 */
static uint8_t  s_revx = 0;         /* 1=X方向反向 */
static uint8_t  s_revy = 1;         /* 1=Y方向反向 */

static uint8_t   s_inited = 0;
static uint8_t   s_cal_mode = 0;   /* 1=校准模式：touch_read 不占用 SPI */

/*================ 软件模拟 SPI（时序照搬正点原子例程） ================*/

/**
 * 微秒级空循环延时（F407 @168MHz 主频）。
 * volatile 防止编译器 -O2 优化掉循环体。
 */
static void tp_delay_us(uint32_t us)
{
    volatile uint32_t i;
    while (us--)
    {
        for (i = 0; i < 168; i++) __NOP();   /* 168MHz 下约 1us */
    }
}

/** 向 XPT2046 写 1 字节（时钟上升沿有效，每次位翻转加 1us 延时防止 -O2 优化问题） */
static void tp_write_byte(uint8_t num)
{
    uint8_t count;
    for (count = 0; count < 8; count++)
    {
        if (num & 0x80) HAL_GPIO_WritePin(TP_TDIN_PORT, TP_TDIN_PIN, GPIO_PIN_SET);
        else            HAL_GPIO_WritePin(TP_TDIN_PORT, TP_TDIN_PIN, GPIO_PIN_RESET);
        num <<= 1;
        HAL_GPIO_WritePin(TP_TCLK_PORT, TP_TCLK_PIN, GPIO_PIN_RESET);
        tp_delay_us(1);
        HAL_GPIO_WritePin(TP_TCLK_PORT, TP_TCLK_PIN, GPIO_PIN_SET);
    }
}

/** 读取 16 位 ADC 值（高 12 位有效），CMD=0xD0 读X / 0x90 读Y */
static uint16_t tp_read_ad(uint8_t cmd)
{
    uint8_t  count;
    uint16_t num = 0;

    HAL_GPIO_WritePin(TP_TCLK_PORT, TP_TCLK_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TP_TDIN_PORT, TP_TDIN_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TP_TCS_PORT,  TP_TCS_PIN,  GPIO_PIN_RESET);  /* 选中 */
    tp_write_byte(cmd);                     /* 发命令字 */
    tp_delay_us(6);                         /* ADS7846 转换时间最长 6us */

    HAL_GPIO_WritePin(TP_TCLK_PORT, TP_TCLK_PIN, GPIO_PIN_RESET);
    tp_delay_us(1);
    HAL_GPIO_WritePin(TP_TCLK_PORT, TP_TCLK_PIN, GPIO_PIN_SET);    /* 清 BUSY */
    tp_delay_us(1);
    HAL_GPIO_WritePin(TP_TCLK_PORT, TP_TCLK_PIN, GPIO_PIN_RESET);

    for (count = 0; count < 16; count++)    /* 读 16 位，下降沿有效 */
    {
        num <<= 1;
        HAL_GPIO_WritePin(TP_TCLK_PORT, TP_TCLK_PIN, GPIO_PIN_RESET);
        tp_delay_us(1);
        HAL_GPIO_WritePin(TP_TCLK_PORT, TP_TCLK_PIN, GPIO_PIN_SET);
        if (HAL_GPIO_ReadPin(TP_DOUT_PORT, TP_DOUT_PIN) == GPIO_PIN_SET) num++;
    }
    num >>= 4;                              /* 高 12 位有效 */
    HAL_GPIO_WritePin(TP_TCS_PORT, TP_TCS_PIN, GPIO_PIN_SET);       /* 释放片选 */
    return num;
}

/** 连续读 READ_TIMES 次，升序排序后去极值取平均（中值滤波） */
static uint16_t tp_read_xoy(uint8_t xy)
{
    uint16_t i, j, sum = 0, temp;
    uint16_t buf[TP_READ_TIMES];

    for (i = 0; i < TP_READ_TIMES; i++) buf[i] = tp_read_ad(xy);
    for (i = 0; i < TP_READ_TIMES - 1; i++)            /* 升序排序 */
        for (j = i + 1; j < TP_READ_TIMES; j++)
            if (buf[i] > buf[j])
            {
                temp = buf[i]; buf[i] = buf[j]; buf[j] = temp;
            }
    for (i = TP_LOST_VAL; i < TP_READ_TIMES - TP_LOST_VAL; i++) sum += buf[i];
    return sum / (TP_READ_TIMES - 2 * TP_LOST_VAL);
}

/** 前后两次采样偏差不超过 TP_ERR_RANGE 才认为有效（提高准确性） */
static uint8_t tp_read_xy2(uint16_t *x, uint16_t *y)
{
    uint16_t x1, y1, x2, y2;

    x1 = tp_read_xoy(0xD0); y1 = tp_read_xoy(0x90);
    x2 = tp_read_xoy(0xD0); y2 = tp_read_xoy(0x90);

    if (((x2 <= x1 && x1 < x2 + TP_ERR_RANGE) || (x1 <= x2 && x2 < x1 + TP_ERR_RANGE)) &&
        ((y2 <= y1 && y1 < y2 + TP_ERR_RANGE) || (y1 <= y2 && y2 < y1 + TP_ERR_RANGE)))
    {
        *x = (x1 + x2) / 2;
        *y = (y1 + y2) / 2;
        return 1;
    }
    return 0;
}

/*================ 对外接口 ================*/

void xpt2046_init(void)
{
    GPIO_InitTypeDef g;

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();

    /* PB1(PEN)/PB2(MISO) 上拉输入 */
    g.Pin   = TP_PEN_PIN | TP_DOUT_PIN;
    g.Mode  = GPIO_MODE_INPUT;
    g.Pull  = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_HIGH;
    HAL_GPIO_Init(GPIOB, &g);

    /* PB0(SCK) 推挽输出 */
    g.Pin   = TP_TCLK_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_PP;
    g.Pull  = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &g);

    /* PC13(CS) 推挽输出 */
    g.Pin   = TP_TCS_PIN;
    HAL_GPIO_Init(GPIOC, &g);

    /* PF11(MOSI) 推挽输出 */
    g.Pin   = TP_TDIN_PIN;
    HAL_GPIO_Init(GPIOF, &g);

    HAL_GPIO_WritePin(TP_TCS_PORT, TP_TCS_PIN, GPIO_PIN_SET);   /* 片选默认拉高 */

    {
        uint16_t x, y;
        tp_read_xy2(&x, &y);    /* 首次读取，完成内部初始化 */
    }
    s_inited = 1;
}

bool xpt2046_read_raw(uint16_t *x, uint16_t *y)
{
    if (!s_inited) xpt2046_init();
    if (HAL_GPIO_ReadPin(TP_PEN_PORT, TP_PEN_PIN) == GPIO_PIN_SET) return false; /* 未按下 */
    return tp_read_xy2(x, y) != 0;
}

bool touch_read(int16_t *x, int16_t *y)
{
    uint16_t rx, ry;
    float    fx, fy;
    int16_t  sx, sy;
    static int16_t  last_x = 0, last_y = 0;   /* 按下期间保持上一次成功坐标 */

    if (!s_inited) xpt2046_init();

    /* 校准模式下禁止 LVGL indev 读 SPI，避免与校准 timer 竞争 */
    if (s_cal_mode) return false;

    /* PEN 高 = 未按下 */
    if (HAL_GPIO_ReadPin(TP_PEN_PORT, TP_PEN_PIN) == GPIO_PIN_SET) return false;

    /* PEN 低 = 物理按下。读数校验失败时不能返回"松开"
     * （会让 LVGL 看到 PRESSED/RELEASED 抖动，导致 RELEASED
     *  点击事件无法触发），而是保持 PRESSED 并沿用上次坐标。 */
    if (tp_read_xy2(&rx, &ry))
    {
        fx = (float)rx;
        fy = (float)ry;

        /* 轴交换 + 线性映射。
         * 方向（正反）由 xfac/yfac 的正负自然决定，不再单独 revx/revy。 */
        if (s_swap)
        {
            sx = (int16_t)(fy * s_xfac + s_xoff);
            sy = (int16_t)(fx * s_yfac + s_yoff);
        }
        else
        {
            sx = (int16_t)(fx * s_xfac + s_xoff);
            sy = (int16_t)(fy * s_yfac + s_yoff);
        }

        if (sx < 0) sx = 0;  else if (sx > 319) sx = 319;
        if (sy < 0) sy = 0;  else if (sy > 239) sy = 239;

        last_x = sx;
        last_y = sy;
    }

    *x = last_x;
    *y = last_y;
    return true;
}

void xpt2046_set_cal(float xfac, float yfac, float xoff, float yoff)
{
    s_xfac = xfac;
    s_yfac = yfac;
    s_xoff = xoff;
    s_yoff = yoff;
}

void xpt2046_set_dir(uint8_t swap, uint8_t revx, uint8_t revy)
{
    s_swap = swap;
    s_revx = revx;
    s_revy = revy;
}

void xpt2046_get_cal(float *xfac, float *yfac, float *xoff, float *yoff)
{
    *xfac = s_xfac;
    *yfac = s_yfac;
    *xoff = s_xoff;
    *yoff = s_yoff;
}

void xpt2046_get_dir(uint8_t *swap, uint8_t *revx, uint8_t *revy)
{
    *swap = s_swap;
    *revx = s_revx;
    *revy = s_revy;
}

void xpt2046_set_cal_mode(uint8_t on)
{
    s_cal_mode = on;
}

uint8_t xpt2046_is_cal_mode(void)
{
    return s_cal_mode;
}
