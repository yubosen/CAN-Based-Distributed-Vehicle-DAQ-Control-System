# -*- coding: utf-8 -*-
"""扩展 car_dashboard.h：5 页枚举 + 从机传感器字段 + 页面函数声明"""
import io

p = r"C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard\ui\car_dashboard.h"

with open(p, "rb") as f:
    raw = f.read()
enc = "utf-8"  # 已确认 UTF-8 无 BOM
s = raw.decode(enc)
s = s.replace("\r\n", "\n")

# 1. PageType 枚举：3 页 -> 5 页
old_page = """typedef enum {
    PAGE_DASHBOARD = 0,   /* 主仪表盘页面 */
    PAGE_DRIVING,         /* 驾驶行为分析页面 */
    PAGE_ALARM,           /* 告警记录页面 */
    PAGE_MAX
} PageType;"""

new_page = """typedef enum {
    PAGE_DASHBOARD = 0,   /* 主仪表盘页面 */
    PAGE_DRIVING,         /* 驾驶行为分析页面 */
    PAGE_ENV,             /* 环境监测页面（温湿度/气压/电位器） */
    PAGE_ALARM,           /* 告警记录页面 */
    PAGE_XIAOZHI,         /* AI 助手小志页面 */
    PAGE_MAX
} PageType;"""

assert s.count(old_page) == 1, "PageType 匹配失败"
s = s.replace(old_page, new_page)

# 2. CarData 加从机传感器字段
old_car = """    /* 里程统计 */
    float total_distance;  /* 本次行程总里程 km */
    float avg_speed;       /* 平均车速 km/h */
} CarData;"""

new_car = """    /* 里程统计 */
    float total_distance;  /* 本次行程总里程 km */
    float avg_speed;       /* 平均车速 km/h */

    /* ===== F103 从机传感器数据（CAN 0x1F0） ===== */
    float temp_inside;     /* 车内温度 SHT3X ℃ */
    float humidity;        /* 车内湿度 SHT3X % */
    float pressure;        /* 大气压 BMP280 hPa */
    float pot1;            /* 电位器1 0-100% */
    float pot2;            /* 电位器2 0-100% */
    bool  buzzer_on;       /* 蜂鸣器状态 true=响 */
    bool  led1_on;         /* LED1(红) 状态 */
    bool  led2_on;         /* LED2(绿) 状态 */
    bool  ev_harsh_accel;  /* 急加速事件标志（触发后由界面确认复位） */
    bool  ev_harsh_brake;  /* 急刹车事件标志 */
} CarData;"""

assert s.count(old_car) == 1, "CarData 匹配失败"
s = s.replace(old_car, new_car)

# 3. 函数声明：新增页面 show
old_fn = """/*============================================================
 * 函数声明 - dashboard_driving.c
 *============================================================*/
void driving_analyze(void);
void driving_reset(void);
void driving_page_show(void);"""

new_fn = """/*============================================================
 * 函数声明 - dashboard_driving.c
 *============================================================*/
void driving_analyze(void);
void driving_reset(void);
void driving_page_show(void);

/*============================================================
 * 函数声明 - dashboard_env.c（环境监测页）
 *============================================================*/
void env_page_show(void);

/*============================================================
 * 函数声明 - dashboard_xiaozhi.c（AI 助手小志页）
 *============================================================*/
void xiaozhi_page_show(void);
void xiaozhi_append(const char *who, const char *text);"""

assert s.count(old_fn) == 1, "函数声明匹配失败"
s = s.replace(old_fn, new_fn)

# 写回（UTF-8，CRLF 行尾）
s = s.replace("\n", "\r\n")
with io.open(p, "w", encoding=enc, newline="") as f:
    f.write(s)
print("car_dashboard.h OK, 大小:", len(s))
