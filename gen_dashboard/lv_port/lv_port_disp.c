/**
 * @file lv_port_disp.c
 * LVGL display driver porting layer for STM32F407 (Keil MDK-ARM)
 *
 * 使用说明：
 * 1. 底层为 lcd_fsmc.c（FSMC 8080 16bit 并口屏驱动，参考实验41 移植）。
 *    调用顺序：LCD_Init() → lv_init() → lv_port_disp_init()。
 * 2. 分辨率自动取自 lcddev（LCD_Init 识别结果），无需手动配置；
 *    如需横屏显示，在 LCD_Init() 前调用 LCD_Display_Dir(1) 即可。
 * 3. 刷新缓冲按屏幕宽度动态分配（LVGL 内存池），行数 DISP_BUF_LINES 可调：
 *    行数越大刷新效率越高，内存占用 = 屏宽 × 行数 × 2 字节。
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_disp.h"
#include "lvgl.h"
#include "lcd_fsmc.h"

#include <stdbool.h>
#include <stdint.h>

/*********************
 *      DEFINES
 *********************/

/* 刷新缓冲行数（内存 = 屏宽 × 行数 × 2 字节，从 LVGL 内存池分配） */
#define DISP_BUF_LINES      20

/**********************
 *  STATIC VARIABLES
 **********************/
static lv_disp_draw_buf_t draw_buf;
static lv_disp_drv_t disp_drv;
static lv_color_t * buf_1;

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void disp_flush_cb(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_port_disp_init(void)
{
    /* LCD_Init() 需先调用，此处使用 lcddev 中识别出的实际分辨率 */
    uint32_t buf_size = (uint32_t)lcddev.width * DISP_BUF_LINES;

    /* 动态分配刷新缓冲（LVGL 内存池） */
    buf_1 = lv_mem_alloc(buf_size * sizeof(lv_color_t));
    LV_ASSERT_MALLOC(buf_1);
    if(buf_1 == NULL) return;

    lv_disp_draw_buf_init(&draw_buf, buf_1, NULL, buf_size);

    /* 注册显示驱动 */
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = lcddev.width;
    disp_drv.ver_res = lcddev.height;
    disp_drv.flush_cb = disp_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void disp_flush_cb(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p)
{
    /* 把缓冲区内容刷到 LCD */
    lcd_flush(area->x1, area->y1, area->x2, area->y2, (uint16_t *)color_p);

    /* 告诉 LVGL 刷新完成（若 LCD 底层是异步/DMA 刷新，请在传输完成中断里调用） */
    lv_disp_flush_ready(disp_drv);
}
