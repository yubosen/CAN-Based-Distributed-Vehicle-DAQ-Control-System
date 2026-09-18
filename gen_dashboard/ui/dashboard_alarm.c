/**
 * @file    dashboard_alarm.c
 * @brief   鍛婅妫€娴嬨€佹晠闅滃脊绐椼€佸憡璀﹁褰曢〉闈? *
 * 鍔熻兘璇存槑锛? *   1. 瀹炴椂妫€娴嬭秴閫?姘存俯杩囬珮/鐢垫睜浣庡帇/杞€熻繃楂?鏁呴殰鐮?鐤插姵椹鹃┒
 *   2. 瑙﹀彂铚傞福鍣ㄥ拰LED鐏紙鏉胯浇纭欢锛? *   3. LVGL寮圭獥鏄剧ず鍛婅淇℃伅
 *   4. 鍛婅璁板綍椤甸潰鏌ョ湅鍘嗗彶鍛婅
 *   5. 鍛婅淇℃伅閫氳繃WiFi鎺ㄩ€佹湇鍔″櫒
 */

#include "car_dashboard.h"
#include "my_fonts/my_font_16.h"
#include "can_obd.h"

/*============================================================
 * 鍛婅璁板綍椤甸潰鎺т欢
 *============================================================*/
static lv_obj_t *scr_alarm = NULL;       /* 鍛婅璁板綍灞忓箷 */
static lv_obj_t *list_alarm = NULL;      /* 鍛婅鍒楄〃 */
static lv_obj_t *btn_clear_alarm;       /* 娓呴櫎鎸夐挳 */
static lv_obj_t *popup = NULL;           /* 寮圭獥瀵硅薄 */
static lv_obj_t *popup_label = NULL;     /* 寮圭獥鏂囧瓧 */
static lv_timer_t *popup_timer = NULL;   /* 寮圭獥鑷姩鍏抽棴瀹氭椂鍣?*/

/*============================================================
 * 鍛婅鍘嗗彶璁板綍锛堢幆褰㈢紦鍐插尯锛屾渶澶?0鏉★級
 *============================================================*/
#define MAX_ALARM_RECORD 20
typedef struct {
    char msg[128];    /* 鍛婅淇℃伅 */
    uint32_t time;    /* 鍙戠敓鏃堕棿锛堢锛?*/
} AlarmRecord;

static AlarmRecord alarm_records[MAX_ALARM_RECORD];
static int alarm_record_cnt = 0;
static int alarm_record_idx = 0;

/*============================================================
 * 鍐呴儴鍑芥暟澹版槑
 *============================================================*/
static void show_popup(const char *msg, lv_color_t color);
static void popup_timer_cb(lv_timer_t *t);
static void btn_clear_cb(lv_event_t *e);
static void add_alarm_record(const char *msg);
static void refresh_alarm_list(void);

/*============================================================
 * 鍛婅妫€娴嬩富鍑芥暟锛堝湪涓诲惊鐜腑姣?00ms璋冪敤涓€娆★級
 *============================================================*/
void alarm_check(void)
{
    bool has_alarm = false;
    char msg[128];
    memset(msg, 0, sizeof(msg));
    memset(&g_alarm, 0, sizeof(AlarmInfo));

    /* 1. 瓒呴€熸娴?*/
    if (g_car.speed > ALARM_SPEED_MAX)
    {
        g_alarm.over_speed = true;
        snprintf(msg, sizeof(msg), "超速警告:%.0f公里/时", g_car.speed);
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xff4444));
        has_alarm = true;
    }

    /* 2. 姘存俯杩囬珮 */
    if (g_car.temp > ALARM_TEMP_MAX)
    {
        g_alarm.temp_high = true;
        snprintf(msg, sizeof(msg), "水温过高:%.1f度", g_car.temp);
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xff4444));
        has_alarm = true;
    }

    /* 3. 鐢垫睜浣庡帇 */
    if (g_car.voltage < ALARM_VOLT_MIN)
    {
        g_alarm.volt_low = true;
        snprintf(msg, sizeof(msg), "电瓶电压低:%.1fV", g_car.voltage);
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xffaa00));
        has_alarm = true;
    }

    /* 4. 杞€熻繃楂?*/
    if (g_car.rpm > ALARM_RPM_MAX)
    {
        g_alarm.rpm_high = true;
        snprintf(msg, sizeof(msg), "转速过高:%.0f", g_car.rpm);
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xff4444));
        has_alarm = true;
    }

    /* 5. 鏁呴殰鐮佹娴?*/
    if (g_car.has_dtc)
    {
        g_alarm.has_dtc = true;
        snprintf(msg, sizeof(msg), "故障码:%s %s", g_car.dtc_code, g_car.dtc_desc);
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xff4444));
        has_alarm = true;
    }

    /* 6. 鐤插姵椹鹃┒妫€娴?*/
    if (g_car.driving_time > FATIGUE_TIME_SEC)
    {
        g_alarm.fatigue = true;
        uint32_t h = g_car.driving_time / 3600;
        snprintf(msg, sizeof(msg), "疲劳驾驶:已驾驶%d小时,请休息!", (int)h);
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xffaa00));
        has_alarm = true;
    }

    /* 纭欢鍛婅杈撳嚭锛堣渹楦ｅ櫒+LED锛?*/
    /* 7. 急刹车检测（F103 上传标志位） */
    if (g_car.ev_harsh_brake)
    {
        snprintf(msg, sizeof(msg), "急刹车!请保持车距!");
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xff4444));
        has_alarm = true;
    }

    /* 8. 急加速检测（F103 上传标志位） */
    if (g_car.ev_harsh_accel)
    {
        snprintf(msg, sizeof(msg), "急加速!注意行车安全");
        add_alarm_record(msg);
        show_popup(msg, lv_color_hex(0xffaa00));
        has_alarm = true;
    }

    if (has_alarm)
    {
        /* 严重告警：蜂鸣器响 + 红灯亮 */
        if (g_alarm.over_speed || g_alarm.temp_high ||
            g_alarm.rpm_high || g_alarm.has_dtc)
        {
            alarm_buzzer_on();
            alarm_led_red(true);
            /* CAN 0x1E0: 下发采集节点执行（蜂鸣器+LED1） */
            can_send_control_frame(CTRL_BUZZER, 1);
            can_send_control_frame(CTRL_LED1, 1);
        }
        /* 轻度告警：黄灯亮 */
        else if (g_alarm.volt_low || g_alarm.fatigue)
        {
            alarm_led_yellow(true);
            can_send_control_frame(CTRL_LED2, 1);
        }

        /* WiFi推送告警到服务器 */
        strncpy(g_alarm.alarm_msg, msg, sizeof(g_alarm.alarm_msg) - 1);

        /* 急刹/急加速：蜂鸣器响 + 告警文本下发语音节点播报（处理后复位事件） */
        if (g_car.ev_harsh_brake || g_car.ev_harsh_accel)
        {
            can_send_control_frame(CTRL_BUZZER, 1);
            can_send_voice_tts(g_alarm.alarm_msg);
            g_car.ev_harsh_brake = false;
            g_car.ev_harsh_accel = false;
        }
    }
    else
    {
        /* 无告警，关闭所有硬件告警 + 下发采集节点复位执行器 */
        alarm_buzzer_off();
        alarm_led_red(false);
        alarm_led_yellow(false);
        can_send_control_frame(CTRL_BUZZER, 0);
        can_send_control_frame(CTRL_LED1, 0);
        can_send_control_frame(CTRL_LED2, 0);
    }
}

/*============================================================
 * 寮圭獥鏄剧ず锛?绉掑悗鑷姩鍏抽棴锛? *============================================================*/
static void show_popup(const char *msg, lv_color_t color)
{
    /* 濡傛灉宸叉湁寮圭獥锛屽厛鍒犻櫎 */
    if (popup != NULL)
    {
        lv_obj_del(popup);
        popup = NULL;
    }
    if (popup_timer != NULL)
    {
        lv_timer_del(popup_timer);
        popup_timer = NULL;
    }

    /* 鍒涘缓寮圭獥瀹瑰櫒 */
    popup = lv_obj_create(lv_scr_act());
    lv_obj_set_size(popup, 180, 45);
    lv_obj_align(popup, LV_ALIGN_TOP_MID, 0, 25);
    lv_obj_set_style_bg_color(popup, lv_color_hex(0x1a1a2e), 0);
    lv_obj_set_style_border_color(popup, color, 0);
    lv_obj_set_style_border_width(popup, 2, 0);
    lv_obj_set_style_radius(popup, 8, 0);
    lv_obj_set_style_pad_all(popup, 2, 0);
    lv_obj_clear_flag(popup, LV_OBJ_FLAG_SCROLLABLE);

    /* 寮圭獥鏂囧瓧 */
    popup_label = lv_label_create(popup);
    lv_label_set_text(popup_label, msg);
    lv_obj_set_style_text_color(popup_label, color, 0);
    lv_obj_set_style_text_font(popup_label, &my_font_16, 0);
    lv_label_set_long_mode(popup_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(popup_label, 170);
    lv_obj_center(popup_label);
    /* 3绉掑悗鑷姩鍏抽棴 */
    popup_timer = lv_timer_create(popup_timer_cb, 3000, NULL);
}

/*============================================================
 * 寮圭獥鑷姩鍏抽棴瀹氭椂鍣ㄥ洖璋? *============================================================*/
static void popup_timer_cb(lv_timer_t *t)
{
    if (popup != NULL)
    {
        lv_obj_del(popup);
        popup = NULL;
    }
    if (popup_timer != NULL)
    {
        lv_timer_del(popup_timer);
        popup_timer = NULL;
    }
}

/*============================================================
 * 娣诲姞鍛婅璁板綍鍒扮幆褰㈢紦鍐插尯
 *============================================================*/
static void add_alarm_record(const char *msg)
{
    /* 閬垮厤閲嶅璁板綍锛堝拰涓婁竴鏉＄浉鍚屽垯璺宠繃锛?*/
    if (alarm_record_cnt > 0)
    {
        int last = (alarm_record_idx == 0) ?
            MAX_ALARM_RECORD - 1 : alarm_record_idx - 1;
        if (strcmp(alarm_records[last].msg, msg) == 0)
            return;
    }

    strncpy(alarm_records[alarm_record_idx].msg, msg, 127);
    alarm_records[alarm_record_idx].time = g_car.driving_time;
    alarm_record_idx = (alarm_record_idx + 1) % MAX_ALARM_RECORD;
    if (alarm_record_cnt < MAX_ALARM_RECORD)
        alarm_record_cnt++;
}

/*============================================================
 * 鍛婅璁板綍椤甸潰鏄剧ず
 *============================================================*/
void alarm_page_show(void)
{
    /* 濡傛灉灞忓箷杩樻病鍒涘缓 */
    if (scr_alarm == NULL)
    {
        scr_alarm = lv_obj_create(NULL);
        lv_obj_set_style_bg_color(scr_alarm, lv_color_hex(0x1a1a2e), 0);
        lv_obj_clear_flag(scr_alarm, LV_OBJ_FLAG_SCROLLABLE);

        /* 鏍囬 */
        lv_obj_t *title = lv_label_create(scr_alarm);
        lv_label_set_text(title, "告警记录");
        lv_obj_set_style_text_color(title, lv_color_hex(0xff4444), 0);
        lv_obj_set_style_text_font(title, &my_font_16, 0);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 3);

        /* 鍛婅鍒楄〃 */
        list_alarm = lv_list_create(scr_alarm);
        lv_obj_set_size(list_alarm, 300, 130);
        lv_obj_align(list_alarm, LV_ALIGN_TOP_MID, 0, 25);
        lv_obj_set_style_bg_color(list_alarm, lv_color_hex(0x16213e), 0);

        /* 娓呴櫎鎸夐挳 */
        btn_clear_alarm = lv_btn_create(scr_alarm);
        lv_obj_set_size(btn_clear_alarm, 80, 28);
        lv_obj_align(btn_clear_alarm, LV_ALIGN_BOTTOM_RIGHT, -10, -5);
        lv_obj_set_style_bg_color(btn_clear_alarm, lv_color_hex(0xff4444), 0);
        lv_obj_set_style_bg_color(btn_clear_alarm, lv_color_hex(0xdc2626), LV_STATE_PRESSED);
        lv_obj_set_style_radius(btn_clear_alarm, 8, 0);
        lv_obj_set_style_pad_all(btn_clear_alarm, 0, 0);
        lv_obj_set_style_shadow_width(btn_clear_alarm, 8, 0);
        lv_obj_set_style_shadow_color(btn_clear_alarm, lv_color_hex(0xff4444), 0);
        lv_obj_set_style_shadow_opa(btn_clear_alarm, 50, 0);

        lv_obj_t *btn_label = lv_label_create(btn_clear_alarm);
        lv_label_set_text(btn_label, "清空");
        lv_obj_set_style_text_color(btn_label, lv_color_hex(0xffffff), 0);
        lv_obj_set_style_text_font(btn_label, &my_font_16, 0);
        lv_obj_center(btn_label);
        lv_obj_add_event_cb(btn_clear_alarm, btn_clear_cb, LV_EVENT_RELEASED, NULL);

        /* 杩斿洖鎸夐挳 */
        lv_obj_t *btn_back = lv_btn_create(scr_alarm);
        lv_obj_set_size(btn_back, 80, 28);
        lv_obj_align(btn_back, LV_ALIGN_BOTTOM_LEFT, 10, -5);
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
        lv_obj_add_event_cb(btn_back, btn_clear_cb, LV_EVENT_RELEASED, (void *)1);
    }

    /* 鍒锋柊鍛婅鍒楄〃 */
    refresh_alarm_list();

    /* 鍔犺浇灞忓箷 */
    lv_scr_load(scr_alarm);
}

/*============================================================
 * 鍒锋柊鍛婅鍒楄〃鍐呭
 *============================================================*/
static void refresh_alarm_list(void)
{
    lv_obj_clean(list_alarm);

    if (alarm_record_cnt == 0)
    {
        lv_obj_t *item_empty = lv_list_add_text(list_alarm, "暂无告警记录");
        lv_obj_set_style_text_font(item_empty, &my_font_16, 0);
        return;
    }

    /* 浠庢渶鏂扮殑璁板綍寮€濮嬫樉绀?*/
    int start = (alarm_record_idx == 0 && alarm_record_cnt == MAX_ALARM_RECORD) ?
        0 : (alarm_record_idx - alarm_record_cnt + MAX_ALARM_RECORD) % MAX_ALARM_RECORD;

    for (int i = 0; i < alarm_record_cnt; i++)
    {
        int idx = (start + i) % MAX_ALARM_RECORD;
        char buf[160];
        uint32_t h = alarm_records[idx].time / 3600;
        uint32_t m = (alarm_records[idx].time % 3600) / 60;
        uint32_t s = alarm_records[idx].time % 60;
        snprintf(buf, sizeof(buf), "%02d:%02d:%02d %s",
                 (int)h, (int)m, (int)s, alarm_records[idx].msg);
        lv_obj_t *item_alarm = lv_list_add_text(list_alarm, buf);
        lv_obj_set_style_text_font(item_alarm, &my_font_16, 0);
    }
}

/*============================================================
 * 娓呴櫎鍛婅璁板綍鎸夐挳鍥炶皟
 *============================================================*/
static void btn_clear_cb(lv_event_t *e)
{
    /* 鍙傛暟=1 琛ㄧず杩斿洖鎸夐挳锛屼笉娓呴櫎璁板綍 */
    if (lv_event_get_user_data(e) != NULL)
    {
        dashboard_switch_page(PAGE_DASHBOARD);
        return;
    }

    /* 娓呴櫎鍛婅璁板綍 */
    alarm_record_cnt = 0;
    alarm_record_idx = 0;
    refresh_alarm_list();
}

/*============================================================
 * 纭欢鍛婅鎺у埗锛堣皟鐢⊿TM32 HAL灞傦紝PC鐗堜负妗╁嚱鏁帮級
 *============================================================*/
void alarm_buzzer_on(void)  { hw_buzzer_on();  }
void alarm_buzzer_off(void) { hw_buzzer_off(); }
void alarm_led_red(bool on) { hw_led_red(on); }
void alarm_led_yellow(bool on) { hw_led_yellow(on); }
