/**
 * @file    dashboard_main.c
 * @brief   LVGL涓讳华琛ㄧ洏椤甸潰 - 閫傞厤2.8瀵?320x240
 *
 * 椤甸潰甯冨眬锛?20x240锛夛細
 *   鈹屸攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? *  鈹?馃殫 Car Dashboard          14:30  鈿?4.2V  鈹? 鐘舵€佹爮
 *  鈹溾攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? *  鈹? 鈹屸攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹?   鈹屸攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹?       鈹? *  鈹? 鈹?杞€熷姬绾?鈹?   鈹?  85   km/h    鈹?       鈹? 涓讳綋鍖? *  鈹? 鈹? 3200    鈹?   鈹? 鈻撯枔鈻撯枒鈻戔枒鈻?娌硅〃  鈹?       鈹? *  鈹? 鈹斺攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹?   鈹斺攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹?       鈹? *  鈹? ECO  D3  92鈩? 12.5km  00:15  Score:87   鈹? 淇℃伅鏍? *  鈹溾攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? *  鈹? [  Dash  ] [ Drive ] [ Alarm ]           鈹? 瀵艰埅鏍? *   鈹斺攢鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹€鈹? */

#include "car_dashboard.h"
#include "my_fonts/my_font_16.h"

/*============================================================
 * 鍏ㄥ眬鍙橀噺瀹氫箟
 *============================================================*/
CarData   g_car;
AlarmInfo g_alarm;
PageType  g_cur_page = PAGE_DASHBOARD;

/*============================================================
 * 椤甸潰鍐呮帶浠舵寚閽? *============================================================*/
static lv_obj_t *scr_dashboard;
static lv_obj_t *scr_boot;            /* 鍚姩灞?*/
static lv_obj_t *boot_arc;            /* 鍚姩杩涘害寮х嚎 */
static lv_obj_t *boot_label_pct;      /* 鍚姩鐧惧垎姣旀枃瀛?*/
static lv_timer_t *boot_timer;        /* 鍚姩瀹氭椂鍣?*/
static int boot_progress = 0;         /* 鍚姩杩涘害 */
static bool boot_done = false;         /* 鍚姩鏄惁瀹屾垚 */

/* 鐘舵€佹爮 */
static lv_obj_t *label_clock;        /* 鏃堕挓 */
static lv_obj_t *label_status_volt;   /* 鐘舵€佹爮鐢靛帇 */
static lv_obj_t *label_gear;          /* 鎸′綅鎸囩ず */

/* 涓讳綋鍖?*/
static lv_obj_t *arc_rpm;
static lv_obj_t *label_rpm_value;
static lv_obj_t *label_rpm_range;     /* RPM閲忕▼鏍囩 */
static lv_obj_t *label_speed;
static lv_obj_t *bar_fuel;            /* 娌硅〃杩涘害鏉?*/
static lv_obj_t *label_fuel_pct;      /* 娌归噺鐧惧垎姣?*/
static lv_obj_t *label_eco;           /* ECO鎸囩ず */

/* 淇℃伅鏍?*/
static lv_obj_t *label_temp;
static lv_obj_t *label_volt;
static lv_obj_t *label_distance;
static lv_obj_t *label_time;
static lv_obj_t *label_score_mini;    /* 灏忚瘎鍒嗘樉绀?*/

/* 搴曢儴鎸夐挳 */
static lv_obj_t *btn_tab[3];
static lv_obj_t *label_alarm_bar;

/*============================================================
 * 鍐呴儴鍑芥暟澹版槑
 *============================================================*/
static void create_boot_screen(void);
static void boot_timer_cb(lv_timer_t *t);
static void create_main_screen(void);
static void create_status_bar(void);
static void create_rpm_arc(void);
static void create_speed_display(void);
static void create_info_bar(void);
static void create_tab_buttons(void);
static void create_alarm_bar(void);
static void btn_tab_event_cb(lv_event_t *e);
static int  calc_gear(void);

/*============================================================
 * 鍚姩鐢婚潰 鈫?2绉掑悗鑷姩杩涘叆浠〃鐩? *============================================================*/
void dashboard_init(void)
{
    memset(&g_car, 0, sizeof(CarData));
    memset(&g_alarm, 0, sizeof(AlarmInfo));
    g_car.temp = 35.0;
    g_car.voltage = 12.0;
    g_car.driving_score = 100;
    g_cur_page = PAGE_DASHBOARD;

    create_main_screen();
    create_boot_screen();
}

/*============================================================
 * 鍚姩鍔ㄧ敾鐢婚潰 (320x240)
 *============================================================*/
static void boot_timer_cb(lv_timer_t *t)
{
    boot_progress += 5;
    lv_arc_set_value(boot_arc, boot_progress);

    char buf[16];
    lv_snprintf(buf, sizeof(buf), "%d%%", boot_progress);
    lv_label_set_text(boot_label_pct, buf);

    if (boot_progress >= 100)
    {
        lv_timer_del(boot_timer);
        boot_timer = NULL;
        lv_scr_load(scr_dashboard);
        lv_obj_del(scr_boot);
        scr_boot = NULL;
        boot_done = true;
    }
}

static void create_boot_screen(void)
{
    scr_boot = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr_boot, lv_color_hex(0x0f172a), 0);
    lv_obj_clear_flag(scr_boot, LV_OBJ_FLAG_SCROLLABLE);

    /* 鏍囬 */
    lv_obj_t *title = lv_label_create(scr_boot);
    lv_label_set_text(title, "车载仪表盘");
    lv_obj_set_style_text_color(title, lv_color_hex(0x00d4ff), 0);
    lv_obj_set_style_text_font(title, &my_font_16, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 40);

    /* 鍓爣棰?*/
    lv_obj_t *sub = lv_label_create(scr_boot);
    lv_label_set_text(sub, "智能车辆监控系统");
    lv_obj_set_style_text_color(sub, lv_color_hex(0x64748b), 0);
    lv_obj_set_style_text_font(sub, &my_font_16, 0);
    lv_obj_align(sub, LV_ALIGN_TOP_MID, 0, 65);

    /* 杩涘害寮х嚎 */
    boot_arc = lv_arc_create(scr_boot);
    lv_obj_set_size(boot_arc, 80, 80);
    lv_obj_align(boot_arc, LV_ALIGN_CENTER, 0, 10);
    lv_arc_set_range(boot_arc, 0, 100);
    lv_arc_set_value(boot_arc, 0);
    lv_arc_set_bg_angles(boot_arc, 135, 45);
    lv_obj_set_style_arc_width(boot_arc, 6, 0);
    lv_obj_set_style_arc_width(boot_arc, 6, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(boot_arc, lv_color_hex(0x1e293b), 0);
    lv_obj_set_style_arc_color(boot_arc, lv_color_hex(0x00d4ff), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(boot_arc, true, 0);
    lv_obj_set_style_arc_rounded(boot_arc, true, LV_PART_INDICATOR);
    lv_obj_remove_style(boot_arc, NULL, LV_PART_KNOB);

    /* 杩涘害鐧惧垎姣?*/
    boot_label_pct = lv_label_create(scr_boot);
    lv_label_set_text(boot_label_pct, "0%");
    lv_obj_set_style_text_color(boot_label_pct, lv_color_hex(0x00d4ff), 0);
    lv_obj_set_style_text_font(boot_label_pct, &my_font_16, 0);
    lv_obj_align_to(boot_label_pct, boot_arc, LV_ALIGN_CENTER, 0, 0);

    /* 搴曢儴鐗堟湰鍙?*/
    lv_obj_t *ver = lv_label_create(scr_boot);
    lv_label_set_text(ver, "STM32F407 | LVGL v8.3 | 车载诊断");
    lv_obj_set_style_text_color(ver, lv_color_hex(0x475569), 0);
    lv_obj_set_style_text_font(ver, &my_font_16, 0);
    lv_obj_align(ver, LV_ALIGN_BOTTOM_MID, 0, -5);

    lv_scr_load(scr_boot);

    boot_timer = lv_timer_create(boot_timer_cb, 40, NULL);
}

/*============================================================
 * 鍒涘缓涓诲睆骞?(320x240)
 *============================================================*/
static void create_main_screen(void)
{
    scr_dashboard = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr_dashboard, lv_color_hex(0x0f172a), 0);
    lv_obj_clear_flag(scr_dashboard, LV_OBJ_FLAG_SCROLLABLE);

    create_status_bar();
    create_alarm_bar();
    create_rpm_arc();
    create_speed_display();
    create_info_bar();
    create_tab_buttons();
}

/*============================================================
 * 鐘舵€佹爮 (椤堕儴30px: 鏃堕挓 + 鐢靛帇 + 鎸′綅)
 *============================================================*/
static void create_status_bar(void)
{
    /* 鐘舵€佹爮鑳屾櫙鏉?*/
    lv_obj_t *bar = lv_obj_create(scr_dashboard);
    lv_obj_set_size(bar, 320, 22);
    lv_obj_align(bar, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x1e293b), 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    /* 鏃堕挓 */
    label_clock = lv_label_create(bar);
    lv_label_set_text(label_clock, "14:30");
    lv_obj_set_style_text_color(label_clock, lv_color_hex(0x00d4ff), 0);
    lv_obj_set_style_text_font(label_clock, &my_font_16, 0);
    lv_obj_align(label_clock, LV_ALIGN_LEFT_MID, 5, 0);

    /* 鎸′綅鎸囩ず */
    label_gear = lv_label_create(bar);
    lv_label_set_text(label_gear, "P");
    lv_obj_set_style_text_color(label_gear, lv_color_hex(0xffaa00), 0);
    lv_obj_set_style_text_font(label_gear, &my_font_16, 0);
    lv_obj_align(label_gear, LV_ALIGN_CENTER, -40, 0);

    /* ECO 鎸囩ず */
    label_eco = lv_label_create(bar);
    lv_label_set_text(label_eco, "节能");
    lv_obj_set_style_text_color(label_eco, lv_color_hex(0x10b981), 0);
    lv_obj_set_style_text_font(label_eco, &my_font_16, 0);
    lv_obj_align(label_eco, LV_ALIGN_CENTER, 40, 0);

    /* 鐢靛帇 */
    label_status_volt = lv_label_create(bar);
    lv_label_set_text(label_status_volt, " 14.2V");
    lv_obj_set_style_text_color(label_status_volt, lv_color_hex(0x00d4ff), 0);
    lv_obj_set_style_text_font(label_status_volt, &my_font_16, 0);
    lv_obj_align(label_status_volt, LV_ALIGN_RIGHT_MID, -5, 0);
}

/*============================================================
 * 杞€熷姬绾胯〃 (宸︿晶, 110x110)
 *============================================================*/
static void create_rpm_arc(void)
{
    /* 鑳屾櫙瀹瑰櫒 */
    lv_obj_t *box = lv_obj_create(scr_dashboard);
    lv_obj_set_size(box, 115, 115);
    lv_obj_align(box, LV_ALIGN_LEFT_MID, 3, 5);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x1e293b), 0);
    lv_obj_set_style_border_color(box, lv_color_hex(0x334155), 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_radius(box, 8, 0);
    lv_obj_set_style_pad_all(box, 3, 0);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

    /* 寮х嚎 */
    arc_rpm = lv_arc_create(box);
    lv_obj_set_size(arc_rpm, 100, 100);
    lv_obj_center(arc_rpm);
    lv_arc_set_range(arc_rpm, 0, 8000);
    lv_arc_set_value(arc_rpm, 0);
    lv_arc_set_bg_angles(arc_rpm, 135, 45);

    lv_obj_set_style_arc_width(arc_rpm, 7, 0);
    lv_obj_set_style_arc_width(arc_rpm, 7, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc_rpm, lv_color_hex(0x334155), 0);
    lv_obj_set_style_arc_color(arc_rpm, lv_color_hex(0x00ff88), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc_rpm, true, 0);
    lv_obj_set_style_arc_rounded(arc_rpm, true, LV_PART_INDICATOR);
    lv_obj_remove_style(arc_rpm, NULL, LV_PART_KNOB);

    /* 杞€熸暟瀛?*/
    label_rpm_value = lv_label_create(box);
    lv_label_set_text(label_rpm_value, "0");
    lv_obj_set_style_text_color(label_rpm_value, lv_color_hex(0x00ff88), 0);
    lv_obj_set_style_text_font(label_rpm_value, &my_font_16, 0);
    lv_obj_align_to(label_rpm_value, arc_rpm, LV_ALIGN_CENTER, 0, -5);

    /* RPM鏍囩 */
    label_rpm_range = lv_label_create(box);
    lv_label_set_text(label_rpm_range, "转速\n0-8000");
    lv_obj_set_style_text_color(label_rpm_range, lv_color_hex(0x64748b), 0);
    lv_obj_set_style_text_font(label_rpm_range, &my_font_16, 0);
    lv_obj_align_to(label_rpm_range, arc_rpm, LV_ALIGN_CENTER, 0, 15);
}

/*============================================================
 * 杞﹂€?+ 娌硅〃 (鍙充晶, 190x115)
 *============================================================*/
static void create_speed_display(void)
{
    lv_obj_t *box = lv_obj_create(scr_dashboard);
    lv_obj_set_size(box, 195, 115);
    lv_obj_align(box, LV_ALIGN_RIGHT_MID, -3, 5);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x1e293b), 0);
    lv_obj_set_style_border_color(box, lv_color_hex(0x334155), 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_radius(box, 8, 0);
    lv_obj_set_style_pad_all(box, 4, 0);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

    /* 杞﹂€熷ぇ鏁板瓧 */
    label_speed = lv_label_create(box);
    lv_label_set_text(label_speed, "0");
    lv_obj_set_style_text_color(label_speed, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(label_speed, &my_font_16, 0);
    lv_obj_align(label_speed, LV_ALIGN_TOP_MID, 0, -2);

    /* km/h 鍗曚綅 */
    lv_obj_t *unit = lv_label_create(box);
    lv_label_set_text(unit, "km/h");
    lv_obj_set_style_text_color(unit, lv_color_hex(0x00d4ff), 0);
    lv_obj_set_style_text_font(unit, &my_font_16, 0);
    lv_obj_align(unit, LV_ALIGN_TOP_MID, 0, 30);

    /* 娌硅〃杩涘害鏉?*/
    lv_obj_t *fuel_label = lv_label_create(box);
    lv_label_set_text(fuel_label, "油量");
    lv_obj_set_style_text_color(fuel_label, lv_color_hex(0x64748b), 0);
    lv_obj_set_style_text_font(fuel_label, &my_font_16, 0);
    lv_obj_align(fuel_label, LV_ALIGN_LEFT_MID, 5, 25);

    bar_fuel = lv_bar_create(box);
    lv_obj_set_size(bar_fuel, 100, 8);
    lv_obj_align(bar_fuel, LV_ALIGN_LEFT_MID, 45, 25);
    lv_bar_set_range(bar_fuel, 0, 100);
    lv_bar_set_value(bar_fuel, 75, LV_ANIM_ON);
    lv_obj_set_style_bg_color(bar_fuel, lv_color_hex(0x334155), 0);
    lv_obj_set_style_radius(bar_fuel, 4, 0);

    /* 娌归噺鐧惧垎姣?*/
    label_fuel_pct = lv_label_create(box);
    lv_label_set_text(label_fuel_pct, "75%");
    lv_obj_set_style_text_color(label_fuel_pct, lv_color_hex(0x00ff88), 0);
    lv_obj_set_style_text_font(label_fuel_pct, &my_font_16, 0);
    lv_obj_align(label_fuel_pct, LV_ALIGN_LEFT_MID, 152, 25);
}

/*============================================================
 * 搴曢儴淇℃伅鏍?(240px瀹? 2琛岀揣鍑?
 *============================================================*/
static void create_info_bar(void)
{
    /* 绗竴琛岋細姘存俯 + 鐢靛帇 + 璇勫垎 */
    label_temp = lv_label_create(scr_dashboard);
    lv_label_set_text(label_temp, " 92度");
    lv_obj_set_style_text_color(label_temp, lv_color_hex(0x00d4ff), 0);
    lv_obj_set_style_text_font(label_temp, &my_font_16, 0);
    lv_obj_align(label_temp, LV_ALIGN_BOTTOM_LEFT, 5, -45);

    label_volt = lv_label_create(scr_dashboard);
    lv_label_set_text(label_volt, " 14.2V");
    lv_obj_set_style_text_color(label_volt, lv_color_hex(0x00d4ff), 0);
    lv_obj_set_style_text_font(label_volt, &my_font_16, 0);
    lv_obj_align(label_volt, LV_ALIGN_BOTTOM_LEFT, 80, -45);

    label_score_mini = lv_label_create(scr_dashboard);
    lv_label_set_text(label_score_mini, " 100");
    lv_obj_set_style_text_color(label_score_mini, lv_color_hex(0x00ff88), 0);
    lv_obj_set_style_text_font(label_score_mini, &my_font_16, 0);
    lv_obj_align(label_score_mini, LV_ALIGN_BOTTOM_RIGHT, -5, -45);

    /* 绗簩琛岋細閲岀▼ + 鏃堕暱 */
    label_distance = lv_label_create(scr_dashboard);
    lv_label_set_text(label_distance, " 0.0公里");
    lv_obj_set_style_text_color(label_distance, lv_color_hex(0x64748b), 0);
    lv_obj_set_style_text_font(label_distance, &my_font_16, 0);
    lv_obj_align(label_distance, LV_ALIGN_BOTTOM_LEFT, 5, -28);

    label_time = lv_label_create(scr_dashboard);
    lv_label_set_text(label_time, " 00:00");
    lv_obj_set_style_text_color(label_time, lv_color_hex(0x64748b), 0);
    lv_obj_set_style_text_font(label_time, &my_font_16, 0);
    lv_obj_align(label_time, LV_ALIGN_BOTTOM_LEFT, 80, -28);
}

/*============================================================
 * 椤堕儴鍛婅鏉? *============================================================*/
static void create_alarm_bar(void)
{
    label_alarm_bar = lv_label_create(scr_dashboard);
    lv_label_set_text(label_alarm_bar, "");
    lv_obj_set_style_bg_color(label_alarm_bar, lv_color_hex(0xff4444), 0);
    lv_obj_set_style_bg_opa(label_alarm_bar, 0, 0);
    lv_obj_set_style_text_color(label_alarm_bar, lv_color_hex(0xff4444), 0);
    lv_obj_set_style_text_font(label_alarm_bar, &my_font_16, 0);
    lv_obj_align(label_alarm_bar, LV_ALIGN_TOP_RIGHT, -5, 2);
    lv_obj_add_flag(label_alarm_bar, LV_OBJ_FLAG_HIDDEN);
}

/*============================================================
 * 搴曢儴鍒囨崲鎸夐挳 (3涓? 姣忎釜65x20)
 *============================================================*/
static void create_tab_buttons(void)
{
    const char *btn_texts[] = {"仪表", "驾驶", "环境", "告警", "小志"};

    for (int i = 0; i < 5; i++)
    {
        btn_tab[i] = lv_btn_create(scr_dashboard);
        lv_obj_set_size(btn_tab[i], 58, 26);
        lv_obj_align(btn_tab[i], LV_ALIGN_BOTTOM_MID, (i - 2) * 64, -3);
        lv_obj_set_style_bg_color(btn_tab[i], lv_color_hex(0x1e293b), 0);
        lv_obj_set_style_bg_color(btn_tab[i], lv_color_hex(0x0ea5e9), LV_STATE_PRESSED);
        lv_obj_set_style_border_color(btn_tab[i], lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_border_width(btn_tab[i], 2, 0);
        lv_obj_set_style_radius(btn_tab[i], 8, 0);
        lv_obj_set_style_pad_all(btn_tab[i], 0, 0);
        lv_obj_set_style_shadow_width(btn_tab[i], 8, 0);
        lv_obj_set_style_shadow_color(btn_tab[i], lv_color_hex(0x00d4ff), 0);
        lv_obj_set_style_shadow_opa(btn_tab[i], 50, 0);

        if (i == 0)
            lv_obj_set_style_border_color(btn_tab[i], lv_color_hex(0x00ff88), 0);

        lv_obj_t *label = lv_label_create(btn_tab[i]);
        lv_label_set_text(label, btn_texts[i]);
        lv_obj_set_style_text_color(label, lv_color_hex(0xffffff), 0);
        lv_obj_set_style_text_font(label, &my_font_16, 0);
        lv_obj_center(label);

        lv_obj_add_event_cb(btn_tab[i], btn_tab_event_cb, LV_EVENT_RELEASED, NULL);
    }
}

/*============================================================
 * 鎸夐挳鍒囨崲浜嬩欢鍥炶皟
 *============================================================*/
static void btn_tab_event_cb(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_target(e);

    if (btn == btn_tab[0])
        dashboard_switch_page(PAGE_DASHBOARD);
    else if (btn == btn_tab[1])
        dashboard_switch_page(PAGE_DRIVING);
    else if (btn == btn_tab[2])
        dashboard_switch_page(PAGE_ENV);
    else if (btn == btn_tab[3])
        dashboard_switch_page(PAGE_ALARM);
    else if (btn == btn_tab[4])
        dashboard_switch_page(PAGE_XIAOZHI);
}

/*============================================================
 * 璁＄畻鎸′綅锛堟ā鎷熻嚜鍔ㄦ尅 P/R/N/D1-D6锛? *============================================================*/
static int calc_gear(void)
{
    if (g_car.speed < 1) return 0;  /* P */
    int gear = (int)(g_car.speed / 15) + 1;
    if (gear > 6) gear = 6;
    return gear;
}

/*============================================================
 * 鍒锋柊浠〃鐩樻暟鎹? *============================================================*/
void dashboard_update(void)
{
    if (!boot_done) return;

    char buf[64];

    /* 鏇存柊杞€熷姬绾?*/
    lv_arc_set_value(arc_rpm, (int)g_car.rpm);
    if (g_car.rpm > ALARM_RPM_MAX)
        lv_obj_set_style_arc_color(arc_rpm, lv_color_hex(0xff4444), LV_PART_INDICATOR);
    else if (g_car.rpm > 4000)
        lv_obj_set_style_arc_color(arc_rpm, lv_color_hex(0xffaa00), LV_PART_INDICATOR);
    else
        lv_obj_set_style_arc_color(arc_rpm, lv_color_hex(0x00ff88), LV_PART_INDICATOR);

    /* 杞€熸暟瀛?*/
    lv_snprintf(buf, sizeof(buf), "%d", (int)g_car.rpm);
    lv_label_set_text(label_rpm_value, buf);

    /* 杞﹂€?*/
    lv_snprintf(buf, sizeof(buf), "%d", (int)g_car.speed);
    lv_label_set_text(label_speed, buf);

    /* 鎸′綅 */
    int gear = calc_gear();
    if (gear == 0)
        lv_snprintf(buf, sizeof(buf), "P");
    else
        lv_snprintf(buf, sizeof(buf), "D%d", gear);
    lv_label_set_text(label_gear, buf);
    lv_obj_set_style_text_color(label_gear,
        gear > 4 ? lv_color_hex(0xffaa00) : lv_color_hex(0x00d4ff), 0);

    /* ECO鎸囩ず锛氭补鑰椾綆浜?涓旀棤鎬ュ姞鍒硅溅 */
    bool eco = (g_car.fuel_average < 7.0f && g_car.harsh_accel_cnt == 0);
    lv_obj_set_style_text_color(label_eco,
        eco ? lv_color_hex(0x10b981) : lv_color_hex(0x475569), 0);

    /* 姘存俯 */
    if (g_car.temp > ALARM_TEMP_MAX)
        lv_snprintf(buf, sizeof(buf), " %.0f度", g_car.temp);
    else
        lv_snprintf(buf, sizeof(buf), "%.0f度", g_car.temp);
    lv_label_set_text(label_temp, buf);
    lv_obj_set_style_text_color(label_temp,
        g_car.temp > ALARM_TEMP_MAX ? lv_color_hex(0xff4444) : lv_color_hex(0x00d4ff), 0);

    /* 鐢靛帇 */
    lv_snprintf(buf, sizeof(buf), " %.1fV", g_car.voltage);
    lv_label_set_text(label_volt, buf);
    lv_obj_set_style_text_color(label_volt,
        g_car.voltage < ALARM_VOLT_MIN ? lv_color_hex(0xffaa00) : lv_color_hex(0x00d4ff), 0);

    /* 鐘舵€佹爮鐢靛帇 */
    lv_label_set_text(label_status_volt, buf);

    /* 閲岀▼ */
    lv_snprintf(buf, sizeof(buf), " %.1f公里", g_car.total_distance);
    lv_label_set_text(label_distance, buf);

    /* 椹鹃┒鏃堕暱 */
    uint32_t h = g_car.driving_time / 3600;
    uint32_t m = (g_car.driving_time % 3600) / 60;
    lv_snprintf(buf, sizeof(buf), " %02d:%02d", (int)h, (int)m);
    lv_label_set_text(label_time, buf);

    /* 灏忚瘎鍒?*/
    lv_snprintf(buf, sizeof(buf), " %d", g_car.driving_score);
    lv_label_set_text(label_score_mini, buf);
    lv_obj_set_style_text_color(label_score_mini,
        g_car.driving_score >= 80 ? lv_color_hex(0x00ff88) :
        g_car.driving_score >= 60 ? lv_color_hex(0xffaa00) : lv_color_hex(0xff4444), 0);

    /* 娌硅〃锛堟牴鎹补鑰椾及绠楁补閲忥紝妯℃嫙浠庢弧娌归€掑噺锛?*/
    int fuel_pct = 100 - (int)(g_car.total_distance * 0.5f);
    if (fuel_pct < 0) fuel_pct = 0;
    if (fuel_pct > 100) fuel_pct = 100;
    lv_bar_set_value(bar_fuel, fuel_pct, LV_ANIM_ON);
    lv_snprintf(buf, sizeof(buf), "%d%%", fuel_pct);
    lv_label_set_text(label_fuel_pct, buf);
    lv_obj_set_style_bg_color(bar_fuel,
        fuel_pct < 20 ? lv_color_hex(0xff4444) :
        fuel_pct < 40 ? lv_color_hex(0xffaa00) : lv_color_hex(0x00ff88), LV_PART_INDICATOR);
    lv_obj_set_style_text_color(label_fuel_pct,
        fuel_pct < 20 ? lv_color_hex(0xff4444) :
        fuel_pct < 40 ? lv_color_hex(0xffaa00) : lv_color_hex(0x00ff88), 0);

    /* 鏃堕挓锛堢敤椹鹃┒鏃堕暱妯℃嫙鏃堕棿锛?*/
    uint32_t total_min = 870 + g_car.driving_time / 60;  /* 浠?4:30寮€濮?*/
    uint32_t ch = (total_min / 60) % 24;
    uint32_t cm = total_min % 60;
    lv_snprintf(buf, sizeof(buf), "%02d:%02d", (int)ch, (int)cm);
    lv_label_set_text(label_clock, buf);
}

/*============================================================
 * 椤甸潰鍒囨崲
 *============================================================*/
void dashboard_switch_page(PageType page)
{
    g_cur_page = page;

    for (int i = 0; i < 5; i++)
    {
        if (i == page)
            lv_obj_set_style_border_color(btn_tab[i], lv_color_hex(0x00ff88), 0);
        else
            lv_obj_set_style_border_color(btn_tab[i], lv_color_hex(0x00d4ff), 0);
    }

    switch (page)
    {
    case PAGE_DASHBOARD:
        lv_scr_load(scr_dashboard);
        break;
    case PAGE_DRIVING:
        driving_page_show();
        break;
    case PAGE_ENV:
        env_page_show();
        break;
    case PAGE_ALARM:
        alarm_page_show();
        break;
    case PAGE_XIAOZHI:
        xiaozhi_page_show();
        break;
    default:
        break;
    }
}

/*============================================================
 * 鏌ヨ鍚姩鏄惁瀹屾垚
 *============================================================*/
bool dashboard_is_ready(void)
{
    return boot_done;
}
