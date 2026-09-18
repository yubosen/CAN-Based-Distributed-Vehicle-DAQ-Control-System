/**
 * @file    car_sim.c
 * @brief   杞﹁締鏁版嵁妯℃嫙鍣? *
 * 鏃犲疄杞︽儏鍐典笅锛岀敤姝ｅ鸡鍑芥暟妯℃嫙杞﹁締浼犳劅鍣ㄦ暟鎹? * 妯℃嫙鍐呭锛氳浆閫?杞﹂€?姘存俯/鐢靛帇/鑺傛皵闂?鏁呴殰鐮? * 鏁版嵁鍙樺寲瑙勫緥绗﹀悎鐪熷疄椹鹃┒鍦烘櫙
 *
 * 鐘舵€佹満寰幆锛?涓樁娈碉紝鍏?2绉掞級锛? *   鎬犻€?3s) 鈫?缂撳姞閫?5s) 鈫?宸¤埅(8s) 鈫?鎬ュ姞閫?3s)
 *   鈫?瓒呴€熷贰鑸?4s) 鈫?鎬ュ噺閫?5s) 鈫?鍋滆溅(2s) 鈫?寰幆
 */

#include "car_dashboard.h"
#include "my_fonts/my_font_16.h"

#ifndef M_PI
#define M_PI 3.14159265358979
#endif

/*============================================================
 * 妯℃嫙椹鹃┒鐘舵€佹満
 *============================================================*/
typedef enum {
    SIM_IDLE,       /* 鎬犻€熺姸鎬?*/
    SIM_ACCEL,      /* 缂撴參鍔犻€?*/
    SIM_CRUISE,     /* 姝ｅ父宸¤埅 */
    SIM_HARD_ACCEL, /* 鎬ュ姞閫?*/
    SIM_OVERSPEED,  /* 瓒呴€熷贰鑸?*/
    SIM_HARD_BRAKE, /* 鎬ュ噺閫?*/
    SIM_STOP,       /* 鍋滆溅鐘舵€?*/
} SimState;

static SimState sim_state = SIM_IDLE;
static float sim_timer = 0;
static float state_timer = 0;
static int sim_cycle_cnt = 0;

/*============================================================
 * 妯℃嫙杞﹁締鏁版嵁
 *
 * @param t  绱鏃堕棿(绉?锛岀敤浜庨┍鍔ㄦ寮﹀嚱鏁? *============================================================*/
void car_simulate(float t)
{
    sim_timer = t;
    state_timer += 0.02;

    switch (sim_state)
    {
    case SIM_IDLE:  /* 鎬犻€燂細杞€?00~1200锛岃溅閫? */
        g_car.rpm = 800 + 200 * sin(t * 2);
        g_car.speed = 0;
        g_car.engine_load = 15 + 5 * sin(t * 3);
        g_car.throttle = 5;
        if (state_timer > 3.0)
        {
            sim_state = SIM_ACCEL;
            state_timer = 0;
        }
        break;

    case SIM_ACCEL:  /* 缂撴參鍔犻€燂細0鈫?0km/h锛?绉?*/
        g_car.rpm = 800 + (state_timer / 5.0) * 3200;
        g_car.speed = (state_timer / 5.0) * 80;
        g_car.engine_load = 60 + 20 * sin(t * 5);
        g_car.throttle = 50 + 30 * sin(t * 3);
        if (state_timer > 5.0)
        {
            sim_state = SIM_CRUISE;
            state_timer = 0;
        }
        break;

    case SIM_CRUISE:  /* 姝ｅ父宸¤埅锛?0km/h锛?绉?*/
        g_car.rpm = 3500 + 500 * sin(t * 0.5);
        g_car.speed = 80 + 5 * sin(t * 0.3);
        g_car.engine_load = 35 + 10 * sin(t * 1.5);
        g_car.throttle = 30 + 10 * sin(t * 2);
        if (state_timer > 8.0)
        {
            sim_state = SIM_HARD_ACCEL;
            state_timer = 0;
        }
        break;

    case SIM_HARD_ACCEL:  /* 鎬ュ姞閫燂細80鈫?30km/h锛?绉?*/
        g_car.rpm = 4000 + (state_timer / 3.0) * 3500;
        g_car.speed = 80 + (state_timer / 3.0) * 50;
        g_car.engine_load = 85 + 10 * sin(t * 8);
        g_car.throttle = 90 + 5 * sin(t * 5);
        if (state_timer > 3.0)
        {
            sim_state = SIM_OVERSPEED;
            state_timer = 0;
        }
        break;

    case SIM_OVERSPEED:  /* 瓒呴€熷贰鑸細130km/h锛?绉掞紙瑙﹀彂瓒呴€熷憡璀︼級 */
        g_car.rpm = 6500 + 300 * sin(t * 1);
        g_car.speed = 130 + 3 * sin(t * 0.5);
        g_car.engine_load = 75 + 10 * sin(t * 2);
        g_car.throttle = 65 + 10 * sin(t * 3);
        if (state_timer > 4.0)
        {
            sim_state = SIM_HARD_BRAKE;
            state_timer = 0;
        }
        break;

    case SIM_HARD_BRAKE:  /* 鎬ュ噺閫燂細130鈫?km/h锛?绉掞紙瑙﹀彂鎬ュ埞杞︼級 */
        g_car.rpm = 7000 - (state_timer / 5.0) * 6200;
        g_car.speed = 130 - (state_timer / 5.0) * 130;
        g_car.engine_load = 20 + 5 * sin(t * 2);
        g_car.throttle = 5;
        if (state_timer > 5.0)
        {
            sim_state = SIM_STOP;
            state_timer = 0;
        }
        break;

    case SIM_STOP:  /* 鍋滆溅 */
        g_car.rpm = 800 + 100 * sin(t * 2);
        g_car.speed = 0;
        g_car.engine_load = 15;
        g_car.throttle = 0;
        if (state_timer > 2.0)
        {
            sim_state = SIM_IDLE;
            state_timer = 0;
            sim_cycle_cnt++;
        }
        break;
    }

    /* 姘存俯锛氶殢椹鹃┒鏃堕暱閫愭笎鍗囬珮鍒?0鈩冿紝鏈€楂樹笉瓒呰繃98鈩?*/
    if (g_car.temp < 90.0)
        g_car.temp += 0.05;
    else
        g_car.temp = 90.0 + 8.0 * sin(t * 0.1);

    /* 鐢垫睜鐢靛帇锛?2.0~14.5V娉㈠姩锛屽拰杞€熸鐩稿叧 */
    g_car.voltage = 12.0 + (g_car.rpm / 6000.0) * 2.5;

    /* 鏈烘补娓╁害锛氭瘮姘存俯楂?~15鈩?*/
    g_car.oil_temp = g_car.temp + 10 + 5 * sin(t * 0.5);

    /* 鏁呴殰鐮侊細杞€熻秴杩?000鏃惰Е鍙慞0117 */
    if (g_car.rpm > 6000 && !g_car.has_dtc)
    {
        g_car.has_dtc = 1;
        strcpy(g_car.dtc_code, "P0117");
        strcpy(g_car.dtc_desc, "冷却液温度传感器低");
    }
    else if (g_car.rpm < 2000 && g_car.has_dtc)
    {
        g_car.has_dtc = 0;
        g_car.dtc_code[0] = '\0';
        g_car.dtc_desc[0] = '\0';
    }

    /* 椹鹃┒鏃堕暱閫掑 */
    /* 驾驶时长按秒递增（此函数每 20ms 调用一次） */
    {
        static float sim_dt_acc = 0;
        sim_dt_acc += 0.02f;
        if (sim_dt_acc >= 1.0f)
        {
            sim_dt_acc -= 1.0f;
            g_car.driving_time++;
        }
    }
}
