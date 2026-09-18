/**
 * @file    car_dashboard.h
 * @brief   车载智能仪表系统 - 公共头文件
 *
 * 定义车辆数据结构、OBD-II PID常量、页面枚举、全局变量声明
 * 被所有模块引用，统一数据接口
 *
 * 架构：FreeRTOS多任务调度 + HTTP数据上传自建网页
 */

#ifndef __CAR_DASHBOARD_H__
#define __CAR_DASHBOARD_H__

#include "lvgl/lvgl.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

/*============================================================
 * OBD-II 标准PID定义
 *============================================================*/
#define PID_ENGINE_RPM      0x0C   /* 发动机转速 */
#define PID_VEHICLE_SPEED   0x0D   /* 车速 */
#define PID_COOLANT_TEMP    0x05   /* 冷却液温度 */
#define PID_BATTERY_VOLT    0x42   /* 电池电压 */
#define PID_THROTTLE_POS    0x11   /* 节气门开度 */
#define PID_ENGINE_LOAD     0x04   /* 发动机负荷 */
#define PID_INTAKE_PRESSURE 0x0B   /* 进气压力 */
#define PID_FUEL_PRESSURE   0x0A   /* 燃油压力 */
#define PID_O2_VOLTAGE      0x14   /* 氧传感器电压 */
#define PID_MAF             0x10   /* 进气量 */
#define PID_AMBIENT_TEMP    0x46   /* 环境温度 */
#define PID_OIL_TEMP        0x5C   /* 机油温度 */

#define OBD_REQUEST_ID      0x7DF  /* OBD-II广播请求ID */
#define OBD_RESPONSE_ID     0x7E8  /* ECU标准响应ID */

/*============================================================
 * 告警阈值
 *============================================================*/
#define ALARM_SPEED_MAX     120    /* 超速阈值 km/h */
#define ALARM_TEMP_MAX      105    /* 水温过高阈值 ℃ */
#define ALARM_VOLT_MIN      11.0   /* 电池低压阈值 V */
#define ALARM_RPM_MAX       6000   /* 转速过高阈值 RPM */
#define FATIGUE_TIME_SEC    7200   /* 疲劳驾驶阈值 2小时 */

/*============================================================
 * 页面枚举
 *============================================================*/
typedef enum {
    PAGE_DASHBOARD = 0,   /* 主仪表盘页面 */
    PAGE_DRIVING,         /* 驾驶行为分析页面 */
    PAGE_ENV,             /* 环境监测页面（温湿度/气压/电位器） */
    PAGE_ALARM,           /* 告警记录页面 */
    PAGE_XIAOZHI,         /* AI 助手小志页面 */
    PAGE_MAX
} PageType;

/*============================================================
 * 车辆数据结构体
 *============================================================*/
typedef struct {
    /* OBD-II读取的实时数据 */
    float rpm;            /* 发动机转速 RPM */
    float speed;          /* 车速 km/h */
    float temp;           /* 冷却液温度 ℃ */
    float voltage;        /* 电池电压 V */
    float throttle;       /* 节气门开度 % */
    float engine_load;    /* 发动机负荷 % */
    float oil_temp;       /* 机油温度 ℃ */

    /* 故障码 */
    int has_dtc;          /* 是否有故障码 */
    char dtc_code[32];    /* 故障码字符串 如"P0117" */
    char dtc_desc[64];    /* 故障码描述 */

    /* 驾驶行为分析 */
    int harsh_accel_cnt;  /* 急加速次数 */
    int harsh_brake_cnt;  /* 急刹车次数 */
    float fuel_instant;   /* 瞬时油耗 L/100km */
    float fuel_average;   /* 平均油耗 L/100km */
    int driving_score;    /* 驾驶评分 0-100 */
    uint32_t driving_time;/* 连续驾驶时长 秒 */

    /* 里程统计 */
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
} CarData;

/*============================================================
 * 告警信息结构体
 *============================================================*/
typedef struct {
    bool over_speed;      /* 超速 */
    bool temp_high;       /* 水温过高 */
    bool volt_low;        /* 电池低压 */
    bool rpm_high;        /* 转速过高 */
    bool has_dtc;         /* 有故障码 */
    bool fatigue;         /* 疲劳驾驶 */
    char alarm_msg[128]; /* 当前告警信息 */
} AlarmInfo;

/*============================================================
 * 全局变量声明
 *============================================================*/
extern CarData   g_car;     /* 车辆实时数据 */
extern AlarmInfo g_alarm;   /* 告警状态 */
extern PageType  g_cur_page;/* 当前页面 */
extern int score_history[10]; /* 评分历史 */
extern int score_hist_idx;    /* 历史索引 */

/*============================================================
 * 函数声明 - dashboard_main.c
 *============================================================*/
void dashboard_init(void);
void dashboard_update(void);
void dashboard_switch_page(PageType page);
bool dashboard_is_ready(void);

/*============================================================
 * 函数声明 - dashboard_alarm.c
 *============================================================*/
void alarm_check(void);
void alarm_buzzer_on(void);
void alarm_buzzer_off(void);
void alarm_led_red(bool on);
void alarm_led_yellow(bool on);
void alarm_page_show(void);

/*============================================================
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
void xiaozhi_append(const char *who, const char *text);

/*============================================================
 * 函数声明 - car_sim.c
 *============================================================*/
void car_simulate(float t);

/*============================================================
 * FreeRTOS 任务声明（实机版，PC版用Win32定时器模拟）
 *============================================================*/
void task_data_sim(void *arg);     /* 数据模拟任务 20ms */
void task_lvgl_refresh(void *arg); /* LVGL刷新任务 20ms */
void task_alarm_check(void *arg);  /* 告警检测任务 500ms */
void task_driving_analyze(void *arg); /* 驾驶分析任务 1s */
void task_http_upload(void *arg);  /* HTTP数据上传任务 3s */

/*============================================================
 * HTTP数据上传结构体（自建网页接收）
 *============================================================*/
typedef struct {
    uint32_t cmd;           /* 命令字 0x0A=实时数据 */
    float rpm;              /* 发动机转速 */
    float speed;            /* 车速 */
    float temp;             /* 冷却液温度 */
    float voltage;          /* 电池电压 */
    float oil_temp;         /* 机油温度 */
    float fuel_instant;     /* 瞬时油耗 */
    float fuel_average;     /* 平均油耗 */
    int32_t driving_score;  /* 驾驶评分 */
    int32_t harsh_accel;    /* 急加速次数 */
    int32_t harsh_brake;    /* 急刹车次数 */
    int32_t has_dtc;        /* 是否有故障码 */
    char dtc_code[32];      /* 故障码 */
    int32_t driving_time;   /* 驾驶时长 */
    float total_distance;    /* 总里程 */
} UploadMsg;

/*============================================================
 * 函数声明 - 硬件驱动（PC版为桩函数，实机版替换HAL调用）
 *============================================================*/
void hw_buzzer_on(void);
void hw_buzzer_off(void);
void hw_led_red(bool on);
void hw_led_yellow(bool on);
void hw_can_init(void);
void hw_http_upload(UploadMsg *msg);  /* HTTP POST上传到自建网页 */
void hw_sd_log_write(const char *msg);

#endif /* __CAR_DASHBOARD_H__ */
