# -*- coding: utf-8 -*-
"""新建 dashboard_xiaozhi.c：AI 助手小志页面（对话 + 指令控制）"""
import io

code = r"""/**
 * @file    dashboard_xiaozhi.c
 * @brief   AI 助手小志页面：对话窗口 + 预设指令按钮
 *
 * 指令按钮通过 CAN 0x1E0 控制 F103 执行器（LED/蜂鸣器），
 * 数据汇报读取 g_car（CAN 0x1F0 解析结果）
 */

#include "car_dashboard.h"
#include "can_obd.h"
#include "my_fonts/my_font_16.h"

/*============================================================
 * 小志页面控件
 *============================================================*/
static lv_obj_t *scr_xiaozhi = NULL;
static lv_obj_t *chat_label = NULL;
static char chat_buf[640];

/*============================================================
 * 追加一条对话到聊天区（自动滚动防溢出）
 *============================================================*/
void xiaozhi_append(const char *who, const char *text)
{
    char line[192];
    size_t len;

    snprintf(line, sizeof(line), "[%s] %s\n", who, text);

    len = strlen(chat_buf);
    if (len + strlen(line) >= sizeof(chat_buf) - 1)
    {
        /* 溢出时丢弃前半段 */
        size_t half = len / 2;
        memmove(chat_buf, chat_buf + half, len - half + 1);
        len = strlen(chat_buf);
    }
    strncat(chat_buf, line, sizeof(chat_buf) - strlen(chat_buf) - 1);

    if (chat_label != NULL)
        lv_label_set_text(chat_label, chat_buf);
}

/*============================================================
 * 指令按钮回调
 *============================================================*/
static void xiaozhi_cmd_cb(lv_event_t *e)
{
    int cmd = (int)(intptr_t)lv_event_get_user_data(e);
    char buf[160];

    switch (cmd)
    {
    case 0:  /* 报车速 */
        snprintf(buf, sizeof(buf), "当前车速 %.0f km/h，转速 %.0f RPM，油量正常",
                 g_car.speed, g_car.rpm);
        break;
    case 1:  /* 报环境 */
        snprintf(buf, sizeof(buf), "车内温度 %.1f℃，湿度 %.1f%%，大气压 %.0f hPa",
                 g_car.temp_inside, g_car.humidity, g_car.pressure);
        break;
    case 2:  /* 开 LED1 */
        can_send_control_frame(CTRL_LED1, 1);
        snprintf(buf, sizeof(buf), "好的，已打开 LED1 红灯");
        break;
    case 3:  /* 关 LED1 */
        can_send_control_frame(CTRL_LED1, 0);
        snprintf(buf, sizeof(buf), "好的，已关闭 LED1");
        break;
    case 4:  /* 响蜂鸣器 */
        can_send_control_frame(CTRL_BUZZER, 1);
        snprintf(buf, sizeof(buf), "好的，蜂鸣器已响");
        break;
    case 5:  /* 停蜂鸣器 */
        can_send_control_frame(CTRL_BUZZER, 0);
        snprintf(buf, sizeof(buf), "好的，蜂鸣器已停止");
        break;
    default:
        snprintf(buf, sizeof(buf), "这个指令我还在学习中…");
        break;
    }

    xiaozhi_append("小志", buf);
}

/*============================================================
 * 返回按钮回调 -> 回仪表盘
 *============================================================*/
static void xiaozhi_back_cb(lv_event_t *e)
{
    dashboard_switch_page(PAGE_DASHBOARD);
}

/*============================================================
 * AI 助手小志页面显示
 *============================================================*/
void xiaozhi_page_show(void)
{
    /* 首次创建屏幕 */
    if (scr_xiaozhi == NULL)
    {
        scr_xiaozhi = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(scr_xiaozhi, lv_color_hex(0x1a1a2e), 0);
        lv_obj_clear_flag(scr_xiaozhi, LV_OBJ_FLAG_SCROLLABLE);

        /* 标题 */
        lv_obj_t *title = lv_label_create(scr_xiaozhi);
        lv_label_set_text(title, "AI 助手 小志");
        lv_obj_set_style_text_color(title, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(title, &my_font_16, 0);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 3);

        /* 对话区 */
        lv_obj_t *chat_box = lv_obj_create(scr_xiaozhi);
        lv_obj_set_size(chat_box, 300, 88);
        lv_obj_align(chat_box, LV_ALIGN_TOP_MID, 0, 26);
        lv_obj_set_style_bg_color(chat_box, lv_color_hex(0x16213e), 0);
        lv_obj_set_style_border_color(chat_box, lv_color_hex(0x334155), 0);
        lv_obj_set_style_border_width(chat_box, 1, 0);
        lv_obj_set_style_radius(chat_box, 8, 0);
        lv_obj_set_style_pad_all(chat_box, 4, 0);
        lv_obj_clear_flag(chat_box, LV_OBJ_FLAG_SCROLLABLE);

        chat_label = lv_label_create(chat_box);
        lv_label_set_text(chat_label, "[小志] 你好，我是 AI 助手小志！\n");
        lv_obj_set_style_text_color(chat_label, lv_color_hex(0x94a3b8), 0);
        lv_obj_set_style_text_font(chat_label, &my_font_16, 0);
        lv_label_set_long_mode(chat_label, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(chat_label, 290);
        lv_obj_align(chat_label, LV_ALIGN_TOP_LEFT, 0, 0);

        snprintf(chat_buf, sizeof(chat_buf), "[小志] 你好，我是 AI 助手小志！\n");

        /* 指令按钮：2 行 3 列 */
        const char *btn_texts[6] = {"报车速", "报环境", "开LED1", "关LED1", "响蜂鸣器", "停蜂鸣器"};
        for (int i = 0; i < 6; i++)
        {
            lv_obj_t *btn = lv_btn_create(scr_xiaozhi);
            lv_obj_set_size(btn, 92, 26);
            lv_obj_align(btn, LV_ALIGN_TOP_MID,
                         (i % 3 - 1) * 100, 122 + (i / 3) * 32);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0x1e293b), 0);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0x0ea5e9), LV_STATE_PRESSED);
            lv_obj_set_style_border_color(btn, lv_color_hex(0x00d4ff), 0);
            lv_obj_set_style_border_width(btn, 2, 0);
            lv_obj_set_style_radius(btn, 8, 0);
            lv_obj_set_style_pad_all(btn, 0, 0);
            lv_obj_set_style_shadow_width(btn, 6, 0);
            lv_obj_set_style_shadow_color(btn, lv_color_hex(0x00d4ff), 0);
            lv_obj_set_style_shadow_opa(btn, 40, 0);

            lv_obj_t *lb = lv_label_create(btn);
            lv_label_set_text(lb, btn_texts[i]);
            lv_obj_set_style_text_color(lb, lv_color_hex(0xffffff), 0);
            lv_obj_set_style_text_font(lb, &my_font_16, 0);
            lv_obj_center(lb);

            lv_obj_add_event_cb(btn, xiaozhi_cmd_cb, LV_EVENT_RELEASED, (void *)(intptr_t)i);
        }

        /* 返回按钮 */
        lv_obj_t *btn_back = lv_btn_create(scr_xiaozhi);
        lv_obj_set_size(btn_back, 90, 26);
        lv_obj_align(btn_back, LV_ALIGN_BOTTOM_MID, 0, -3);
        lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x1e293b), 0);
        lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x0ea5e9), LV_STATE_PRESSED);
        lv_obj_set_style_border_color(btn_back, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_border_width(btn_back, 2, 0);
        lv_obj_set_style_radius(btn_back, 8, 0);
        lv_obj_set_style_pad_all(btn_back, 0, 0);
        lv_obj_set_style_shadow_width(btn_back, 6, 0);
        lv_obj_set_style_shadow_color(btn_back, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_shadow_opa(btn_back, 40, 0);

        lv_obj_t *back_label = lv_label_create(btn_back);
        lv_label_set_text(back_label, "返回");
        lv_obj_set_style_text_color(back_label, lv_color_hex(0xffffff), 0);
        lv_obj_set_style_text_font(back_label, &my_font_16, 0);
        lv_obj_center(back_label);
        lv_obj_add_event_cb(btn_back, xiaozhi_back_cb, LV_EVENT_RELEASED, NULL);
    }

    /* 加载屏幕 */
    lv_scr_load(scr_xiaozhi);
}
"""

p = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\dashboard_xiaozhi.c"
with io.open(p, "w", encoding="utf-8", newline="\r\n") as f:
    f.write(code)
print("dashboard_xiaozhi.c OK,", len(code), "bytes")
