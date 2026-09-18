/**
 * @file lv_port_indev.c
 * LVGL input device porting layer for STM32F407 (Keil MDK-ARM)
 *
 * 使用说明：
 * 1. 触摸屏（LV_PORT_USE_TOUCH = 1）：
 *    - 实现 touch_read()：返回触摸坐标与按下状态；
 *    - 若使用 XPT2046 等 SPI 触摸芯片，在 touch_read() 中通过 SPI 读取坐标并做校准；
 *    - 若 LCD 驱动自带触摸读取（如正点原子 tp_dev），直接调用即可。
 * 2. 按键/编码器导航（LV_PORT_USE_KEYPAD = 1）：
 *    - 实现 keypad_read()，把按键编码为 LV_KEY_*（LV_KEY_NEXT/PREV/ENTER 等）；
 *    - 常用于无触摸屏时的界面导航。
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_indev.h"
#include "lvgl.h"

#include <stdbool.h>
#include <stdint.h>

/**********************
 *  STATIC VARIABLES
 **********************/
#if LV_PORT_USE_TOUCH
static lv_indev_drv_t indev_drv_touch;
#endif

#if LV_PORT_USE_KEYPAD
static lv_indev_drv_t indev_drv_keypad;
#endif

/**********************
 *  STATIC PROTOTYPES
 **********************/
#if LV_PORT_USE_TOUCH
static void touch_read_cb(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
#endif

#if LV_PORT_USE_KEYPAD
static void keypad_read_cb(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
#endif

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

/**
 * 底层触摸读取函数 —— 启用触摸时用户必须实现！
 * @param x  输出触摸 X 坐标（0 ~ DISP_HOR_RES-1）
 * @param y  输出触摸 Y 坐标（0 ~ DISP_VER_RES-1）
 * @return true=触摸按下，false=未按下
 */
#if LV_PORT_USE_TOUCH
extern bool touch_read(lv_coord_t * x, lv_coord_t * y);
#endif

void lv_port_indev_init(void)
{
#if LV_PORT_USE_TOUCH
    lv_indev_drv_init(&indev_drv_touch);
    indev_drv_touch.type = LV_INDEV_TYPE_POINTER;
    indev_drv_touch.read_cb = touch_read_cb;
    lv_indev_drv_register(&indev_drv_touch);
#endif

#if LV_PORT_USE_KEYPAD
    lv_indev_drv_init(&indev_drv_keypad);
    indev_drv_keypad.type = LV_INDEV_TYPE_KEYPAD;
    indev_drv_keypad.read_cb = keypad_read_cb;
    lv_indev_drv_register(&indev_drv_keypad);
#endif
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

#if LV_PORT_USE_TOUCH
static void touch_read_cb(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    lv_coord_t x = 0, y = 0;
    bool pressed = touch_read(&x, &y);

    data->point.x = x;
    data->point.y = y;
    data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}
#endif

#if LV_PORT_USE_KEYPAD
static void keypad_read_cb(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    uint32_t key = LV_KEY_NONE;

    /* 在此读取按键并映射为 LV_KEY_*（示例）：
     * if(btn_ok_pressed())      key = LV_KEY_ENTER;
     * else if(btn_up_pressed()) key = LV_KEY_UP;
     * else if(btn_dn_pressed()) key = LV_KEY_DOWN;
     */

    data->key = key;
    data->state = (key != LV_KEY_NONE) ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}
#endif
