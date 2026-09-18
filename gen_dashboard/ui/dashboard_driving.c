/**
 * @file    dashboard_driving.c
 * @brief   椹鹃┒琛屼负鍒嗘瀽椤甸潰 - 閫傞厤2.8瀵?320x240
 *
 * 椤甸潰甯冨眬锛?20x240锛夛細
 *   鈹屸攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? *  鈹?Driving Analysis                    14:30   鈹? 鏍囬鏍? *  鈹溾攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? *  鈹? 璇勫垎寮х嚎     鈹? 鎬ュ姞閫? 3    鎬ュ埞杞? 1       鈹? *  鈹?   87        鈹? 鐬椂娌硅€? 6.5  骞冲潎: 7.2     鈹? *  鈹?  /100       鈹? 閲岀▼: 12.5km  鍧囬€? 45km/h   鈹? *  鈹? EXCELLENT   鈹? 鐤插姵: SAFE  娌硅垂: 9.0        鈹? *  鈹溾攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹粹攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? *  鈹?璇勫垎瓒嬪娍鏉″舰鍥?(鏈€杩?0娆?                    鈹? 瓒嬪娍鍥? *  鈹溾攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? *  鈹? [Back]                                      鈹? 鎸夐挳
 *   鈹斺攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? */

#include "car_dashboard.h"
#include "my_fonts/my_font_16.h"
#include "flash_score.h"

/*============================================================
 * 椹鹃┒鍒嗘瀽椤甸潰鎺т欢
 *============================================================*/
static lv_obj_t *scr_driving = NULL;
static lv_obj_t *arc_score;
static lv_obj_t *label_score;
static lv_obj_t *label_grade;          /* 璇勭骇鏂囧瓧 */
static lv_obj_t *label_harsh_accel;
static lv_obj_t *label_harsh_brake;
static lv_obj_t *label_fuel_instant;
static lv_obj_t *label_fuel_average;
static lv_obj_t *label_distance;
static lv_obj_t *label_avg_speed;
static lv_obj_t *label_cur_speed;
static lv_obj_t *label_fatigue;         /* 鐤插姵鐘舵€?*/
static lv_obj_t *label_cost;            /* 娌硅垂浼扮畻 */
static lv_obj_t *bar_chart[10];         /* 璇勫垎瓒嬪娍鏉″舰鍥?*/

/*============================================================
 * 鍐呴儴鍙橀噺
 *============================================================*/
static float last_speed = 0;
static uint32_t last_time = 0;

/*============================================================
 * 鍐呴儴鍑芥暟澹版槑
 *============================================================*/
static void btn_back_cb(lv_event_t *e);

/*============================================================
 * 椹鹃┒琛屼负鍒嗘瀽锛堟瘡1绉掕皟鐢ㄤ竴娆★級
 *============================================================*/
void driving_analyze(void)
{
    g_car.driving_time++;   /* total driving seconds +1 per call (1s timer) */
    /* 每 1 秒由定时器调用一次，加速度直接取每秒速度变化 (km/h/s) */
    float accel = g_car.speed - last_speed;

    if (accel > 10.0f && g_car.speed > 20)
        g_car.harsh_accel_cnt++;

    if (accel < -10.0f && last_speed > 20)
        g_car.harsh_brake_cnt++;

    if (g_car.speed > 5 && g_car.rpm > 800)
        g_car.fuel_instant = (g_car.rpm * 0.002f * g_car.engine_load / 100.0f)
                           / (g_car.speed / 100.0f);
    else
        g_car.fuel_instant = 0;

    if (g_car.total_distance > 0.1)
    {
        g_car.fuel_average = 7.0f
            + g_car.harsh_accel_cnt * 0.1f
            + g_car.harsh_brake_cnt * 0.05f;
        if (g_car.fuel_average > 15.0f)
            g_car.fuel_average = 15.0f;
    }

    int score = 100;
    score -= g_car.harsh_accel_cnt * 5;
    score -= g_car.harsh_brake_cnt * 4;
    if (g_car.fuel_average > 8.0f)
        score -= (int)(g_car.fuel_average - 8.0f) * 3;
    if (g_car.speed > ALARM_SPEED_MAX)
        score -= 10;
    if (score < 0) score = 0;
    if (score > 100) score = 100;
    g_car.driving_score = score;

    if (g_car.speed > 0)
        g_car.total_distance += g_car.speed / 3600.0f;
    if (g_car.driving_time > 0)
        g_car.avg_speed = g_car.total_distance / (g_car.driving_time / 3600.0f);

    /* 评分变化时滚动记录到历史（10 条环形）并保存到 Flash */
    static int last_recorded_score = -1;
    if (score != last_recorded_score)
    {
        score_history[score_hist_idx] = score;
        score_hist_idx = (score_hist_idx + 1) % 10;
        last_recorded_score = score;
        flash_score_save();   /* 掉电保存，下次上电恢复 */
    }

    last_speed = g_car.speed;
    last_time = g_car.driving_time;
}

/*============================================================
 * 閲嶇疆椹鹃┒缁熻
 *============================================================*/
void driving_reset(void)
{
    g_car.harsh_accel_cnt = 0;
    g_car.harsh_brake_cnt = 0;
    g_car.total_distance = 0;
    g_car.driving_time = 0;
    g_car.driving_score = 100;
    last_speed = 0;
    last_time = 0;
}

/*============================================================
 * 椹鹃┒鍒嗘瀽椤甸潰鏄剧ず (320x240)
 *============================================================*/
void driving_page_show(void)
{
    if (scr_driving == NULL)
    {
        scr_driving = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(scr_driving, lv_color_hex(0x0f172a), 0);
        lv_obj_clear_flag(scr_driving, LV_OBJ_FLAG_SCROLLABLE);

        /* 鏍囬鏍忚儗鏅?*/
        lv_obj_t *topbar = lv_obj_create(scr_driving);
        lv_obj_set_size(topbar, 320, 20);
        lv_obj_align(topbar, LV_ALIGN_TOP_LEFT, 0, 0);
        lv_obj_set_style_bg_color(topbar, lv_color_hex(0x1e293b), 0);
        lv_obj_set_style_border_width(topbar, 0, 0);
        lv_obj_set_style_radius(topbar, 0, 0);
        lv_obj_set_style_pad_all(topbar, 0, 0);
        lv_obj_clear_flag(topbar, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t *title = lv_label_create(topbar);
        lv_label_set_text(title, "驾驶分析");
        lv_obj_set_style_text_color(title, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(title, &my_font_16, 0);
        lv_obj_align(title, LV_ALIGN_LEFT_MID, 5, 0);

        /* 宸︿晶璇勫垎鍖?(115x115) */
        lv_obj_t *score_box = lv_obj_create(scr_driving);
        lv_obj_set_size(score_box, 115, 120);
        lv_obj_align(score_box, LV_ALIGN_LEFT_MID, 3, 5);
        lv_obj_set_style_bg_color(score_box, lv_color_hex(0x1e293b), 0);
        lv_obj_set_style_border_color(score_box, lv_color_hex(0x334155), 0);
        lv_obj_set_style_border_width(score_box, 1, 0);
        lv_obj_set_style_radius(score_box, 8, 0);
        lv_obj_set_style_pad_all(score_box, 2, 0);
        lv_obj_clear_flag(score_box, LV_OBJ_FLAG_SCROLLABLE);

        /* 璇勫垎寮х嚎 */
        arc_score = lv_arc_create(score_box);
        lv_obj_set_size(arc_score, 70, 70);
        lv_obj_align(arc_score, LV_ALIGN_TOP_MID, 0, 5);
        lv_arc_set_range(arc_score, 0, 100);
        lv_arc_set_value(arc_score, 100);
        lv_arc_set_bg_angles(arc_score, 135, 45);
        lv_obj_set_style_arc_width(arc_score, 5, 0);
        lv_obj_set_style_arc_width(arc_score, 5, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(arc_score, lv_color_hex(0x334155), 0);
        lv_obj_set_style_arc_color(arc_score, lv_color_hex(0x00ff88), LV_PART_INDICATOR);
        lv_obj_set_style_arc_rounded(arc_score, true, 0);
        lv_obj_set_style_arc_rounded(arc_score, true, LV_PART_INDICATOR);
        lv_obj_remove_style(arc_score, NULL, LV_PART_KNOB);

        /* 璇勫垎鏁板瓧 */
        label_score = lv_label_create(score_box);
        lv_label_set_text(label_score, "100");
        lv_obj_set_style_text_color(label_score, lv_color_hex(0x00ff88), 0);
        lv_obj_set_style_text_font(label_score, &my_font_16, 0);
        lv_obj_align_to(label_score, arc_score, LV_ALIGN_CENTER, 0, 0);

        /* 璇勭骇鏍囩 */
        label_grade = lv_label_create(score_box);
        lv_label_set_text(label_grade, "优秀");
        lv_obj_set_style_text_color(label_grade, lv_color_hex(0x00ff88), 0);
        lv_obj_set_style_text_font(label_grade, &my_font_16, 0);
        lv_obj_align(label_grade, LV_ALIGN_BOTTOM_MID, 0, -2);

        /* 鍙充晶鏁版嵁鍖?(195x115) */
        lv_obj_t *data_box = lv_obj_create(scr_driving);
        lv_obj_set_size(data_box, 195, 120);
        lv_obj_align(data_box, LV_ALIGN_RIGHT_MID, -3, 5);
        lv_obj_set_style_bg_color(data_box, lv_color_hex(0x1e293b), 0);
        lv_obj_set_style_border_color(data_box, lv_color_hex(0x334155), 0);
        lv_obj_set_style_border_width(data_box, 1, 0);
        lv_obj_set_style_radius(data_box, 8, 0);
        lv_obj_set_style_pad_all(data_box, 3, 0);
        lv_obj_clear_flag(data_box, LV_OBJ_FLAG_SCROLLABLE);

        /* 绗?琛岋細鎬ュ姞閫?+ 鎬ュ埞杞?*/
        label_harsh_accel = lv_label_create(data_box);
        lv_label_set_text(label_harsh_accel, "急加速:0");
        lv_obj_set_style_text_color(label_harsh_accel, lv_color_hex(0xffaa00), 0);
        lv_obj_set_style_text_font(label_harsh_accel, &my_font_16, 0);
        lv_obj_align(label_harsh_accel, LV_ALIGN_TOP_LEFT, 2, 2);

        label_harsh_brake = lv_label_create(data_box);
        lv_label_set_text(label_harsh_brake, "急刹车:0");
        lv_obj_set_style_text_color(label_harsh_brake, lv_color_hex(0xff4444), 0);
        lv_obj_set_style_text_font(label_harsh_brake, &my_font_16, 0);
        lv_obj_align(label_harsh_brake, LV_ALIGN_TOP_LEFT, 100, 2);

        /* 绗?琛岋細鐬椂娌硅€?+ 骞冲潎娌硅€?*/
        label_fuel_instant = lv_label_create(data_box);
        lv_label_set_text(label_fuel_instant, "瞬时:0.0");
        lv_obj_set_style_text_color(label_fuel_instant, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(label_fuel_instant, &my_font_16, 0);
        lv_obj_align(label_fuel_instant, LV_ALIGN_TOP_LEFT, 2, 25);

        label_fuel_average = lv_label_create(data_box);
        lv_label_set_text(label_fuel_average, "平均:0.0");
        lv_obj_set_style_text_color(label_fuel_average, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(label_fuel_average, &my_font_16, 0);
        lv_obj_align(label_fuel_average, LV_ALIGN_TOP_LEFT, 100, 25);

        /* 绗?琛岋細閲岀▼ + 鍧囬€?*/
        label_cur_speed = lv_label_create(data_box);
        lv_label_set_text(label_cur_speed, "速度:0");
        lv_obj_set_style_text_color(label_cur_speed, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(label_cur_speed, &my_font_16, 0);
        lv_obj_align(label_cur_speed, LV_ALIGN_TOP_LEFT, 2, 46);

        label_avg_speed = lv_label_create(data_box);
        lv_label_set_text(label_avg_speed, "均速:0");
        lv_obj_set_style_text_color(label_avg_speed, lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_text_font(label_avg_speed, &my_font_16, 0);
        lv_obj_align(label_avg_speed, LV_ALIGN_TOP_LEFT, 100, 46);

        label_distance = lv_label_create(data_box);
        lv_label_set_text(label_distance, " 0.0公里");
        lv_obj_set_style_text_color(label_distance, lv_color_hex(0x64748b), 0);
        lv_obj_set_style_text_font(label_distance, &my_font_16, 0);
        lv_obj_align(label_distance, LV_ALIGN_TOP_LEFT, 2, 68);

        /* 绗?琛岋細鐤插姵鐘舵€?+ 娌硅垂浼扮畻 */
        label_fatigue = lv_label_create(data_box);
        lv_label_set_text(label_fatigue, " 正常");
        lv_obj_set_style_text_color(label_fatigue, lv_color_hex(0x10b981), 0);
        lv_obj_set_style_text_font(label_fatigue, &my_font_16, 0);
        lv_obj_align(label_fatigue, LV_ALIGN_TOP_LEFT, 100, 68);

        label_cost = lv_label_create(data_box);
        lv_label_set_text(label_cost, " 0.0元");
        lv_obj_set_style_text_color(label_cost, lv_color_hex(0xffaa00), 0);
        lv_obj_set_style_text_font(label_cost, &my_font_16, 0);
        lv_obj_align(label_cost, LV_ALIGN_TOP_LEFT, 2, 90);

        /* 瓒嬪娍鍥炬爣棰?*/
        lv_obj_t *chart_title = lv_label_create(scr_driving);
        lv_label_set_text(chart_title, "评分记录");
        lv_obj_set_style_text_color(chart_title, lv_color_hex(0x64748b), 0);
        lv_obj_set_style_text_font(chart_title, &my_font_16, 0);
        lv_obj_align(chart_title, LV_ALIGN_BOTTOM_LEFT, 10, -62);

        /* 10鏍规潯褰㈠浘锛堣瘎鍒嗗巻鍙茶秼鍔匡級 */
        for (int i = 0; i < 10; i++)
        {
            bar_chart[i] = lv_bar_create(scr_driving);
            lv_obj_set_size(bar_chart[i], 16, 40);
            lv_obj_align(bar_chart[i], LV_ALIGN_BOTTOM_LEFT, 10 + i * 18, -20);
            lv_bar_set_range(bar_chart[i], 0, 100);
            lv_bar_set_value(bar_chart[i], 100, LV_ANIM_OFF);
            lv_obj_set_style_bg_color(bar_chart[i], lv_color_hex(0x1e293b), 0);
            lv_obj_set_style_radius(bar_chart[i], 3, 0);
        }

        /* 杩斿洖鎸夐挳 */
        lv_obj_t *btn_back = lv_btn_create(scr_driving);
        lv_obj_set_size(btn_back, 80, 28);
        lv_obj_align(btn_back, LV_ALIGN_BOTTOM_RIGHT, -5, -5);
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

        lv_obj_add_event_cb(btn_back, btn_back_cb, LV_EVENT_RELEASED, NULL);
    }

    /* 鍒锋柊椤甸潰鏁版嵁 */
    char buf[64];

    /* 璇勫垎寮х嚎 */
    lv_arc_set_value(arc_score, g_car.driving_score);
    lv_snprintf(buf, sizeof(buf), "%d", g_car.driving_score);
    lv_label_set_text(label_score, buf);

    lv_color_t score_color;
    const char *grade_text;
    if (g_car.driving_score >= 80)
    {
        score_color = lv_color_hex(0x00ff88);
        grade_text = "优秀";
    }
    else if (g_car.driving_score >= 60)
    {
        score_color = lv_color_hex(0xffaa00);
        grade_text = "良好";
    }
    else
    {
        score_color = lv_color_hex(0xff4444);
        grade_text = "较差";
    }

    lv_obj_set_style_text_color(label_score, score_color, 0);
    lv_obj_set_style_arc_color(arc_score, score_color, LV_PART_INDICATOR);
    lv_label_set_text(label_grade, grade_text);
    lv_obj_set_style_text_color(label_grade, score_color, 0);

    /* 鎬ュ姞閫?鎬ュ埞杞?*/
    lv_snprintf(buf, sizeof(buf), "急加速:%d", g_car.harsh_accel_cnt);
    lv_label_set_text(label_harsh_accel, buf);

    lv_snprintf(buf, sizeof(buf), "急刹车:%d", g_car.harsh_brake_cnt);
    lv_label_set_text(label_harsh_brake, buf);

    /* 娌硅€?*/
    lv_snprintf(buf, sizeof(buf), "瞬时:%.1f", g_car.fuel_instant);
    lv_label_set_text(label_fuel_instant, buf);

    lv_snprintf(buf, sizeof(buf), "平均:%.1f", g_car.fuel_average);
    lv_label_set_text(label_fuel_average, buf);

    /* 閲岀▼鍜屽钩鍧囪溅閫?*/
    lv_snprintf(buf, sizeof(buf), "速度:%.0f", g_car.speed);
    lv_label_set_text(label_cur_speed, buf);

    lv_snprintf(buf, sizeof(buf), "均速:%.0f", g_car.avg_speed);
    lv_label_set_text(label_avg_speed, buf);

    lv_snprintf(buf, sizeof(buf), " %.1f公里", g_car.total_distance);
    lv_label_set_text(label_distance, buf);

    /* 鐤插姵鐘舵€?*/
    if (g_car.driving_time > FATIGUE_TIME_SEC)
    {
        lv_label_set_text(label_fatigue, " 疲劳!");
        lv_obj_set_style_text_color(label_fatigue, lv_color_hex(0xff4444), 0);
    }
    else if (g_car.driving_time > 3600)
    {
        lv_label_set_text(label_fatigue, " 注意!");
        lv_obj_set_style_text_color(label_fatigue, lv_color_hex(0xffaa00), 0);
    }
    else
    {
        lv_label_set_text(label_fatigue, " 正常");
        lv_obj_set_style_text_color(label_fatigue, lv_color_hex(0x10b981), 0);
    }

    /* 娌硅垂浼扮畻 (娌逛环8鍏?L) */
    float cost = g_car.total_distance * g_car.fuel_average / 100.0f * 8.0f;
    lv_snprintf(buf, sizeof(buf), " %.1f元", cost);
    lv_label_set_text(label_cost, buf);

    /* 鏇存柊瓒嬪娍鍥?*/
    for (int i = 0; i < 10; i++)
    {
        int val = score_history[i];
        lv_bar_set_value(bar_chart[i], val, LV_ANIM_ON);

        if (val >= 80)
            lv_obj_set_style_bg_color(bar_chart[i], lv_color_hex(0x00ff88), LV_PART_INDICATOR);
        else if (val >= 60)
            lv_obj_set_style_bg_color(bar_chart[i], lv_color_hex(0xffaa00), LV_PART_INDICATOR);
        else
            lv_obj_set_style_bg_color(bar_chart[i], lv_color_hex(0xff4444), LV_PART_INDICATOR);
    }

    lv_scr_load(scr_driving);
}

/*============================================================
 * 杩斿洖鎸夐挳鍥炶皟
 *============================================================*/
static void btn_back_cb(lv_event_t *e)
{
    dashboard_switch_page(PAGE_DASHBOARD);
}
