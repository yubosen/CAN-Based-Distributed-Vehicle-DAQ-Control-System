/**
 * @file    hw_stub.c
 * @brief   硬件抽象桩函数（嵌入式实机版）
 *
 * 原 Windows 工程中 hw_* 函数以 printf 模拟外设动作，
 * 嵌入式版在未接入真实外设前提供空实现，保证仪表逻辑可编译运行。
 *
 * 实机接入后按需替换：
 *   - hw_buzzer_on/off     -> GPIO 驱动蜂鸣器（如 PB1）
 *   - hw_led_red/yellow    -> GPIO 驱动报警 LED（探索者板载 LED0/LED1）
 *   - hw_can_init          -> CAN 外设初始化（500kbps）
 *   - hw_http_upload       -> ESP8266/以太网 HTTP POST
 *   - hw_sd_log_write      -> SD 卡日志写入
 */

#include "car_dashboard.h"

/* 驾驶评分历史（原 Windows main.c 定义，嵌入式补于此） */
int score_history[10] = {100,100,100,100,100,100,100,100,100,100};
int score_hist_idx = 0;

void hw_buzzer_on(void)
{
    /* TODO: 蜂鸣器 GPIO 置位 */
}

void hw_buzzer_off(void)
{
    /* TODO: 蜂鸣器 GPIO 复位 */
}

void hw_led_red(bool on)
{
    (void)on;
    /* TODO: 红色报警 LED */
}

void hw_led_yellow(bool on)
{
    (void)on;
    /* TODO: 黄色报警 LED */
}

void hw_can_init(void)
{
    /* TODO: CAN 初始化 500kbps */
}

void hw_http_upload(UploadMsg *msg)
{
    (void)msg;
    /* TODO: HTTP 数据上传 */
}

void hw_sd_log_write(const char *msg)
{
    (void)msg;
    /* TODO: SD 卡日志 */
}
