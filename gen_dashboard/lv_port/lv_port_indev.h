/**
 * @file lv_port_indev.h
 * LVGL input device porting layer for STM32F407
 */

#ifndef LV_PORT_INDEV_H
#define LV_PORT_INDEV_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

/*********************
 *      DEFINES
 *********************/

/* 1: 启用触摸屏输入；0: 禁用（仅显示） */
#define LV_PORT_USE_TOUCH   1

/* 1: 启用按键输入（可选，如编码器/方向键导航）；0: 禁用 */
#define LV_PORT_USE_KEYPAD  0

/**********************
 * GLOBAL PROTOTYPES
 **********************/
void lv_port_indev_init(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_PORT_INDEV_H*/
