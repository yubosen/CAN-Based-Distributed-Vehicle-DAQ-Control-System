# -*- coding: utf-8 -*-
"""新建 dashboard_env.c：环境监测页（SHT3X 温湿度 + BMP280 气压 + 电位器）"""
import io

code = r"""/**
 * @file    dashboard_env.c
 * @brief   环境监测页面：车内温湿度(SHT3X) + 大气压(BMP280) + 2x电位器
 *
 * 数据来源：F103 从机 CAN 0x1F0 解析后写入 g_car
 */

#include "car_dashboard.h"
#include "my_fonts/my_font_16.h"

/*============================================================
 * 环境页面控件
 *============================================================*/
static lv_obj_t *scr_env = NULL;
static lv_obj_t *label_val[5];

/*============================================================
 * 返回按钮回调 -> 回仪表盘
 *============================================================*/
static void env_back_cb(lv_event_t *e)
{
    dashboard_switch_page(PAGE_DASHBOARD);
}

/*============================================================
 * 环境监测页面显示
 *============================================================*/
void env_page_show(void)
{
    /* 首次创建屏幕 */
    if (scr_env == NULL)
    {
        scr_env = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(scr_env, lv_color_hex(0x1a1a2e), 0);
        lv_obj_clear_flag(scr_env, LV_OBJ_FLAG_SCROLLABLE);

        /* 标题 */
        lv_obj_t *title = lv_label_create(scr_env);
        lv_label_set_text(title, "环境监测");
        lv_obj_set_style_text_color(title, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(title, &my_font_16, 0);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 3);

        /* 数据行：名称(左) + 数值(右) */
        const char *names[] = {"车内温度", "湿  度", "大气压", "电位器1", "电位器2"};
        for (int i = 0; i < 5; i++)
        {
            lv_obj_t *lb = lv_label_create(scr_env);
            lv_label_set_text(lb, names[i]);
            lv_obj_set_style_text_color(lb, lv_color_hex(0x64748b), 0);
            lv_obj_set_style_text_font(lb, &my_font_16, 0);
            lv_obj_align(lb, LV_ALIGN_TOP_LEFT, 25, 35 + i * 30);

            label_val[i] = lv_label_create(scr_env);
            lv_label_set_text(label_val[i], "--");
            lv_obj_set_style_text_color(label_val[i], lv_color_hex(0x00ff88), 0);
            lv_obj_set_style_text_font(label_val[i], &my_font_16, 0);
            lv_obj_align(label_val[i], LV_ALIGN_TOP_RIGHT, -25, 35 + i * 30);
        }

        /* 底部提示 */
        lv_obj_t *tip = lv_label_create(scr_env);
        lv_label_set_text(tip, "数据来自 F103 从机 (CAN)");
        lv_obj_set_style_text_color(tip, lv_color_hex(0x475569), 0);
        lv_obj_set_style_text_font(tip, &my_font_16, 0);
        lv_obj_align(tip, LV_ALIGN_BOTTOM_MID, 0, -35);

        /* 返回按钮 */
        lv_obj_t *btn_back = lv_btn_create(scr_env);
        lv_obj_set_size(btn_back, 90, 28);
        lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -3);
        lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x1e293b), 0);
        lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x0ea5e9), LV_STATE_PRESSED);
        lv_obj_set_style_border_color(btn_back, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_border_width(btn_back, 2, 0);
        lv_obj_set_style_radius(btn_back, 8, 0);
        lv_obj_set_style_pad_all(btn_back, 0, 0);
        lv_obj_set_style_shadow_width(btn_back, 8, 0);
        lv_obj_set_style_shadow_color(btn_back, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_shadow_opa(btn_back, 50, 0);

        lv_obj_t *back_label = lv_label_create(btn_back);
        lv_label_set_text(back_label, "返回");
        lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
        lv_obj_set_style_text_font(back_label, &my_font_16, 0);
        lv_obj_center(back_label);
        lv_obj_add_event_cb(btn_back, env_back_cb, LV_EVENT_RELEASED, NULL);
    }

    /* 刷新数据 */
    char buf[32];

    lv_snprintf(buf, sizeof(buf), "%.1f ℃", g_car.temp_inside);
    lv_label_set_text(label_val[0], buf);

    lv_snprintf(buf, sizeof(buf), "%.1f %%", g_car.humidity);
    lv_label_set_text(label_val[1], buf);

    lv_snprintf(buf, sizeof(buf), "%.0f hPa", g_car.pressure);
    lv_label_set_text(label_val[2], buf);

    lv_snprintf(buf, sizeof(buf), "%.0f %%", g_car.pot1);
    lv_label_set_text(label_val[3], buf);

    lv_snprintf(buf, sizeof(buf), "%.0f %%", g_car.pot2);
    lv_label_set_text(label_val[4], buf);

    /* 加载屏幕 */
    lv_scr_load(scr_env);
}
"""

p = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_env.c"
with io.open(p, "w", encoding="utf-8", newline="\r\n") as f:
    f.write(code)
print("dashboard_env.c OK,", len(code), "bytes")
