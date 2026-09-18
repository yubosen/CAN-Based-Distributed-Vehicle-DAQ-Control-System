/**
 * @file    touch_calibrate.h
 * @brief   电阻触摸屏四角校准（LVGL 顶层图层实现）
 *
 * 首次上电自动进入校准：屏幕 4 个角依次显示十字，用触笔/指甲点按中心，
 * 程序采集 XPT2046 物理坐标自动计算 xfac/yfac/xoff/yoff 并存入内部
 * Flash 扇区11（0x080E0000），此后掉电不丢、无需再校准。
 */
#ifndef __TOUCH_CALIBRATE_H__
#define __TOUCH_CALIBRATE_H__

/* 检查校准标记：已校准则恢复参数直接返回；未校准则启动校准流程。
 * 在 dashboard_init() 之前调用一次即可。 */
void touch_calibrate_check(void);

#endif /* __TOUCH_CALIBRATE_H__ */
