/**
 * @file    touch_xpt2046.h
 * @brief   XPT2046 电阻触摸屏驱动（探索者板引脚，软件模拟 SPI）
 *
 * 引脚（正点原子探索者例程 touch.h）：
 *   T_PEN  = PB1   (输入，触摸按下检测，低电平按下)
 *   T_MISO = PB2   (输入，XPT2046 DOUT)
 *   T_MOSI = PF11  (输出，XPT2046 DIN)
 *   T_SCK  = PB0   (输出，时钟)
 *   T_CS   = PC13  (输出，片选，低有效)
 */
#ifndef __TOUCH_XPT2046_H__
#define __TOUCH_XPT2046_H__

#include <stdint.h>
#include <stdbool.h>

/* 初始化 GPIO（PB0/PB1/PB2/PC13/PF11），上电调用一次即可 */
void xpt2046_init(void);

/* LVGL indev 读取接口：
 * 返回 true=触摸按下并输出屏幕坐标(x:0~319, y:0~239)
 * 返回 false=未按下 */
bool touch_read(int16_t *x, int16_t *y);

/* 读取 XPT2046 原始 ADC 坐标（0~4095），用于调试/标定 */
bool xpt2046_read_raw(uint16_t *x, uint16_t *y);

/* 设置线性校准参数（默认值见 touch_xpt2046.c，可实测后调用覆盖） */
void xpt2046_set_cal(float xfac, float yfac, float xoff, float yoff);

/* 设置轴方向：swap=1 交换XY（横屏常见）；revx/revy=1 反向 */
void xpt2046_set_dir(uint8_t swap, uint8_t revx, uint8_t revy);

/* 查询当前校准参数与方向（供触摸校准模块使用） */
void xpt2046_get_cal(float *xfac, float *yfac, float *xoff, float *yoff);
void xpt2046_get_dir(uint8_t *swap, uint8_t *revx, uint8_t *revy);

/* 校准模式互斥：
 * on=1 时 touch_read() 直接返回 false（不占用 SPI），只允许
 * xpt2046_read_raw() 读取——避免校准 timer 与 LVGL indev 同时
 * 操作软件 SPI 导致读数错乱。校准完成需置回 0。 */
void xpt2046_set_cal_mode(uint8_t on);

/* 查询是否处于校准模式（供调试/其他 SPI 用户避免竞争） */
uint8_t xpt2046_is_cal_mode(void);

#endif /* __TOUCH_XPT2046_H__ */
