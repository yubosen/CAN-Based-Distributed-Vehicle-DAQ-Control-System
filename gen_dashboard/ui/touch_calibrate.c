/**
 * @file    touch_calibrate.c
 * @brief   电阻触摸屏四角校准（LVGL 顶层图层 + 内部 Flash 存储）
 *
 * 流程：
 *  1. 上电检查 Flash 扇区11 校准标记，有参数则恢复并跳过；
 *  2. 无参数 -> 在 lv_layer_top() 显示全屏校准 UI，4 个角依次出十字；
 *  3. 物理轮询 XPT2046（不经过映射），检测"\346\214\211\344\270\213->\346\235\276\345\274\200"记录一个角；
 *  4. 4 角齐全后按线性映射反推 xfac/yfac/xoff/yoff；
 *  5. 方向异常（xfac/yfac 为负）自动翻转轴并重新校准（最多 8 次）；
 *  6. 成功写入 Flash，删除校准 UI，露出正常界面。
 *
 * 依赖：touch_xpt2046.c（xpt2046_read_raw / set_cal / set_dir）
 *       lvgl（lv_timer / lv_layer_top）
 */

#include "touch_calibrate.h"
#include "touch_xpt2046.h"
#include "lvgl.h"

#include "stm32f4xx_hal.h"
#include <math.h>

/*================ 校准参数 Flash 存储（扇区11，与 flash_score 的扇区10 不冲突） ================*/
#define CAL_FLASH_SECTOR    FLASH_SECTOR_11
#define CAL_FLASH_BASE      0x080E0000u
#define CAL_FLASH_MAGIC     0xCA11CA1Bu

typedef struct
{
    uint32_t magic;      /* 有效性魔数 */
    float    xfac;       /* 原始坐标 -> 屏幕坐标 比例 */
    float    yfac;
    float    xoff;       /* 偏移 */
    float    yoff;
    uint8_t  swap;       /* 轴交换 */
    uint8_t  revx;       /* X 反向 */
    uint8_t  revy;       /* Y 反向 */
    uint8_t  pad;
} cal_data_t;

/*================ 校准状态 ================*/
#define CAL_SCREEN_W   320
#define CAL_SCREEN_H   240
#define CAL_PT_MARGIN  20              /* 校准点距边距 */

typedef enum { CAL_STEP_0, CAL_STEP_1, CAL_STEP_2, CAL_STEP_3, CAL_STEP_DONE } cal_step_t;

static cal_step_t     s_step;
static uint16_t       s_raw[4][2];        /* 4 角物理坐标 */
static uint8_t        s_pen_prev;         /* 上次 PEN 状态（1=按下） */
static uint16_t       s_rx_prev, s_ry_prev;
static uint8_t        s_try_cnt;          /* 方向翻转重试次数 */

static lv_timer_t    *s_timer = NULL;
static lv_obj_t      *s_scr   = NULL;     /* 全屏校准层 */
static lv_obj_t      *s_label = NULL;
static lv_obj_t      *s_raw_label = NULL;   /* 实时显示 ADC 原始值 */
static lv_obj_t      *s_dot   = NULL;     /* 中心圆点 */
static lv_obj_t      *s_cross_h = NULL;   /* 十字横线 */
static lv_obj_t      *s_cross_v = NULL;   /* 十字竖线 */

/*================ Flash 读写 ================*/

static void cal_flash_erase(void)
{
    FLASH_EraseInitTypeDef er;
    uint32_t err = 0;

    HAL_FLASH_Unlock();
    er.TypeErase   = FLASH_TYPEERASE_SECTORS;
    er.Sector      = CAL_FLASH_SECTOR;
    er.NbSectors   = 1;
    er.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    HAL_FLASHEx_Erase(&er, &err);
    HAL_FLASH_Lock();
}

static void cal_flash_save(const cal_data_t *c)
{
    uint32_t *p = (uint32_t *)c;

    cal_flash_erase();
    HAL_FLASH_Unlock();
    for (int i = 0; i < (int)(sizeof(cal_data_t) / 4); i++)
    {
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, CAL_FLASH_BASE + i * 4u, p[i]);
    }
    HAL_FLASH_Lock();
}

static uint8_t cal_flash_load(cal_data_t *c)
{
    const cal_data_t *f = (const cal_data_t *)CAL_FLASH_BASE;

    if (f->magic != CAL_FLASH_MAGIC) return 0;
    *c = *f;
    return 1;
}

/*================ 校准 UI ================*/

static void cal_ui_show_point(uint8_t idx)
{
    static const lv_coord_t pts[4][2] = {
        { CAL_PT_MARGIN,                      CAL_PT_MARGIN },                       /* 左上 */
        { CAL_SCREEN_W - CAL_PT_MARGIN,       CAL_PT_MARGIN },                       /* 右上 */
        { CAL_PT_MARGIN,                      CAL_SCREEN_H - CAL_PT_MARGIN },        /* 左下 */
        { CAL_SCREEN_W - CAL_PT_MARGIN,       CAL_SCREEN_H - CAL_PT_MARGIN }         /* 右下 */
    };
    lv_coord_t cx = pts[idx][0], cy = pts[idx][1];

    /* 中心圆点 */
    lv_obj_set_pos(s_dot, cx - 5, cy - 5);

    /* 十字横线（贯穿点） */
    lv_line_set_points(s_cross_h, (lv_point_t[]){ {cx - 35, cy}, {cx + 35, cy} }, 2);
    /* 十字竖线 */
    lv_line_set_points(s_cross_v, (lv_point_t[]){ {cx, cy - 35}, {cx, cy + 35} }, 2);

    char buf[48];
    lv_snprintf(buf, sizeof(buf), "\350\247\246\346\221\270\346\240\241\345\207\206  %d/4\n\350\257\267\347\202\271\346\214\211\345\215\201\345\255\227\344\270\255\345\277\203", idx + 1);
    lv_label_set_text(s_label, buf);
}

static void cal_ui_create(void)
{
    s_scr = lv_obj_create(lv_layer_top());
    lv_obj_set_size(s_scr, CAL_SCREEN_W, CAL_SCREEN_H);
    lv_obj_set_pos(s_scr, 0, 0);
    lv_obj_set_style_bg_color(s_scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_scr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_scr, 0, 0);
    lv_obj_set_style_pad_all(s_scr, 0, 0);

    s_label = lv_label_create(s_scr);
    lv_obj_set_style_text_color(s_label, lv_color_white(), 0);
    lv_obj_align(s_label, LV_ALIGN_TOP_MID, 0, 20);

    s_raw_label = lv_label_create(s_scr);
    lv_obj_set_style_text_color(s_raw_label, lv_color_hex(0xffaa00), 0);
    lv_obj_align(s_raw_label, LV_ALIGN_BOTTOM_MID, 0, -10);

    s_dot = lv_obj_create(s_scr);
    lv_obj_set_size(s_dot, 10, 10);
    lv_obj_set_style_radius(s_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_dot, lv_palette_main(LV_PALETTE_RED), 0);
    lv_obj_set_style_bg_opa(s_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_dot, 0, 0);

    s_cross_h = lv_line_create(s_scr);
    lv_obj_set_style_line_color(s_cross_h, lv_color_white(), 0);
    lv_obj_set_style_line_width(s_cross_h, 1, 0);

    s_cross_v = lv_line_create(s_scr);
    lv_obj_set_style_line_color(s_cross_v, lv_color_white(), 0);
    lv_obj_set_style_line_width(s_cross_v, 1, 0);

    cal_ui_show_point(0);
}

static void cal_ui_destroy(void)
{
    xpt2046_set_cal_mode(0);   /* 解除 SPI 占用，恢复 LVGL 触摸 */
    if (s_scr) { lv_obj_del(s_scr); s_scr = NULL; }
    if (s_timer) { lv_timer_del(s_timer); s_timer = NULL; }
}

/*================ 参数计算 ================*/

/** 依据 4 角物理坐标反推校准参数（探索者官方算法）。
 *
 *  映射模型（方向由 xfac/yfac 正负自然决定，无需单独反向标志）：
 *     屏X = inX * xfac + xoff     屏Y = inY * yfac + yoff
 *  inX/inY 取决于 swap：swap=1 时 inX=raw_y、inY=raw_x（横屏常见）。
 *
 *  枚举 swap=0/1 两种组合，选择比例在合理范围内的方案。
 *  返回 1=成功；0=全部组合不合理（提示重新点按）。 */
static uint8_t cal_compute(void)
{
    float a0, a1;       /* 屏X 方向的输入（点0/1 对应通道） */
    float b0, b2;       /* 屏Y 方向的输入（点0/2 对应通道） */
    float xf, yf, xo, yo;
    uint8_t sw;

    for (sw = 0; sw <= 1; sw++)
    {
        if (sw)
        {
            a0 = (float)s_raw[0][1]; a1 = (float)s_raw[1][1];  /* 屏X 用 raw_y */
            b0 = (float)s_raw[0][0]; b2 = (float)s_raw[2][0];  /* 屏Y 用 raw_x */
        }
        else
        {
            a0 = (float)s_raw[0][0]; a1 = (float)s_raw[1][0];
            b0 = (float)s_raw[0][1]; b2 = (float)s_raw[2][1];
        }
        if (a1 == a0 || b2 == b0) continue;

        /* 点0=左上(20,20) 点1=右上(300,20) 点2=左下(20,220) */
        xf = (CAL_SCREEN_W - 2 * CAL_PT_MARGIN) / (a1 - a0);   /* 280/dx，可负=反向 */
        yf = (CAL_SCREEN_H - 2 * CAL_PT_MARGIN) / (b2 - b0);   /* 200/dy，可负=反向 */

        /* 合理性：2.8 寸 320x240 屏，比例应在 0.02~0.5 范围 */
        if (fabsf(xf) < 0.02f || fabsf(xf) > 0.5f) continue;
        if (fabsf(yf) < 0.02f || fabsf(yf) > 0.5f) continue;

        xo = CAL_PT_MARGIN - xf * a0;
        yo = CAL_PT_MARGIN - yf * b0;

        xpt2046_set_dir(sw, 0, 0);   /* 方向已由比例正负表达，反向标志恒 0 */
        xpt2046_set_cal(xf, yf, xo, yo);
        return 1;
    }
    return 0;
}

/*================ 校准状态机（20ms 定时轮询） ================*/

static void cal_timer_cb(lv_timer_t *tm)
{
    uint16_t rx, ry;
    uint8_t  pen;

    (void)tm;
    pen = xpt2046_read_raw(&rx, &ry) ? 1u : 0u;   /* 按下=1 */

    /* 实时显示当前 ADC 值 */
    if (pen)
    {
        char rb[32];
        lv_snprintf(rb, sizeof(rb), "raw=%d,%d", (int)s_rx_prev, (int)s_ry_prev);
        lv_label_set_text(s_raw_label, rb);
    }

    /* 检测一次完整点击：按下过 -> 松开 */
    if (s_pen_prev && !pen)
    {
        if (s_step < CAL_STEP_DONE)
        {
            s_raw[s_step][0] = s_rx_prev;
            s_raw[s_step][1] = s_ry_prev;
            s_step = (cal_step_t)(s_step + 1);
            if (s_step < CAL_STEP_DONE)
            {
                cal_ui_show_point(s_step);
            }
            else
            {
                if (cal_compute())
                {
                    /* 保存当前方向参数到 Flash */
                    cal_data_t c;
                    uint8_t swap, revx, revy;

                    xpt2046_get_dir(&swap, &revx, &revy);
                    c.magic = CAL_FLASH_MAGIC;
                    xpt2046_get_cal(&c.xfac, &c.yfac, &c.xoff, &c.yoff);
                    c.swap = swap; c.revx = 0; c.revy = 0; c.pad = 0;
                    cal_flash_save(&c);

                    cal_ui_destroy();
                    return;
                }
                else
                {
                    /* 方向/参数不合理：回到第 1 点重试 */
                    s_try_cnt++;
                    if (s_try_cnt >= 8)
                    {
                        cal_ui_destroy();
                        return;
                    }
                    s_step = CAL_STEP_0;
                    cal_ui_show_point(0);
                }
            }
        }
    }

    if (pen)
    {
        s_rx_prev = rx;
        s_ry_prev = ry;
    }
    s_pen_prev = pen;
}

/*================ 对外接口 ================*/

/** 强制校准检测：上电后 3 秒内点按触摸屏超过 200ms 返回 1。
 *  用于已存过校准参数但坐标仍不对时重新校准（无需擦除 Flash）。
 *  误触发时校准界面会自动出现，点完 4 角即可。 */
static uint8_t cal_force_requested(void)
{
    uint32_t t0 = HAL_GetTick();
    uint32_t hold = 0;
    uint16_t x, y;

    while (HAL_GetTick() - t0 < 3000)
    {
        if (xpt2046_read_raw(&x, &y))
        {
            hold += 20;
            if (hold > 200) return 1;   /* 连续按压超过 200ms */
        }
        else
        {
            hold = 0;
        }
        HAL_Delay(20);
    }
    return 0;
}

void touch_calibrate_check(void)
{
    cal_data_t c;

    if (!cal_force_requested() && cal_flash_load(&c))
    {
        /* 已有校准：恢复参数，跳过校准（方向由比例正负表达，反向标志恒 0） */
        xpt2046_set_cal(c.xfac, c.yfac, c.xoff, c.yoff);
        xpt2046_set_dir(c.swap, 0, 0);
        return;
    }

    /* 未校准：启动校准流程（禁止 LVGL indev 抢 SPI） */
    xpt2046_set_cal_mode(1);
    s_step = CAL_STEP_0;
    s_pen_prev = 0;
    s_rx_prev = s_ry_prev = 0;
    s_try_cnt = 0;

    cal_ui_create();
    s_timer = lv_timer_create(cal_timer_cb, 20, NULL);
}
