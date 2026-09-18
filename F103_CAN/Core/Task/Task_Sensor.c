/**
  ******************************************************************************
  * @file    Task_Sensor.c
  * @brief   传感器采集任务 —— 200ms 周期
  ******************************************************************************
  * 每个周期做的事情：
  *   1. I2C1 读 SHT30  -> 温度、湿度
  *   2. I2C1 读 MPU6050 -> 加速度、角速度，并做急刹车 / 急加速判定
  *   3. TIM3 编码器计数 -> 电机转速 -> 车速
  *   4. 电位器、大气压（目前是固定值，硬件接好后替换）
  *   5. 结果写进 App_Data 共享区
  *   6. 刷新 OLED，并通过 USART1 打印一行
  ******************************************************************************
  */
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "task.h"
#include "main.h"
#include "usart.h"

#include "App_Data.h"
#include "mpu6050.h"
#include "SHT30.h"
#include "oled.h"

#include <stdio.h>
#include <math.h>

/* ============================== 任务周期 ============================== */
#define SENSOR_PERIOD_MS        200u

/* ========================= 还没接的硬件（固定值） ========================= */
/* 电位器 ADC 还没做，先发固定值 0x80（约 1.65V），接上 ADC 后替换成真实值 */
#define POT1_FIXED_VALUE        128u
#define POT2_FIXED_VALUE        128u
/* 大气压传感器也没有，固定发 101.0 kPa */
#define PRESS_FIXED_X10         1010u

/* ======================== 编码器测速（MG310） ======================== */
/*
 * TIM3 编码器模式已经在 CubeMX 里配好了（PB4=CH1 / PB5=CH2，部分重映射，
 * IC1/IC2 滤波 10，TI12 四倍频），所以这里开着。
 */
#define USE_ENCODER             1

#define SPEED_FIXED_KMH         0u      /* USE_ENCODER=0 时上发的固定车速 */
#define RPM_FIXED               0u      /* USE_ENCODER=0 时上发的固定转速 */

/* ---- 机械参数：按你实际的车模改 ---- */
#define ENCODER_PPR             11u     /* MG310 霍尔编码器每转脉冲数（单相） */
#define ENCODER_MULT            4u      /* TIM3 编码器模式四倍频（CH1/CH2 双边沿）*/
#define GEAR_RATIO              30u     /* 减速比 */
#define WHEEL_DIAMETER_MM       65u     /* 车轮直径 mm */

/* 电机还没接上时 PB4/PB5 是悬空的，会随机抖出 ±1~2 个计数。
   增量绝对值不超过这个数就当成静止，顺便也滤掉真实编码器的静止抖动。 */
#define ENCODER_DEADBAND_CNT    2

#define COUNTS_PER_WHEEL_REV    (ENCODER_PPR * ENCODER_MULT * GEAR_RATIO)      /* 1320 */
/* 车轮周长(km) / 每圈计数 = 一个计数对应的行驶距离(km) */
#define KM_PER_COUNT            (3.14159265f * ((float)WHEEL_DIAMETER_MM / 1000000.0f) \
                                 / (float)COUNTS_PER_WHEEL_REV)

#if USE_ENCODER
#include "tim.h"
#endif

/* ====================== 急刹车 / 急加速 判定参数 ====================== */
/*
 * MPU6050 的安装方向决定了「车头」对应哪个轴：
 *   模块平放，车头朝 Y 轴 -> MPU_FWD_AXIS = 1（默认）
 *   车头朝 X 轴           -> MPU_FWD_AXIS = 0
 * 装反了就改 MPU_FWD_SIGN。
 */
#define MPU_FWD_AXIS            1       /* 0=X  1=Y  2=Z          */
#define MPU_FWD_SIGN            1       /* 1=车头朝轴正向  -1=反向 */

#define ACCEL_LPF_ALPHA         0.6f    /* 一阶低通系数，越小越平滑 */

#define BRAKE_THRESH_G          (-0.30f)  /* 前向减速度超过 0.30g 判为急刹车 */
#define ACCEL_THRESH_G          ( 0.30f)  /* 前向加速度超过 0.30g 判为急加速 */
#define FLAG_CONFIRM_CNT        2u        /* 连续 N 次超阈值才认定（抗抖动）    */
#define FLAG_HOLD_MS            1000u     /* 认定后标志位保持时间 ms            */

#define ACCEL_CAL_SAMPLES       20u       /* 上电静止零偏标定采样次数           */

/* ============================== 私有变量 ============================== */
static float    s_fwd_lpf    = 0.0f;    /* 前向加速度低通滤波结果 g */
static uint8_t  s_brake_cnt  = 0u;
static uint8_t  s_accel_cnt  = 0u;
static uint32_t s_brake_hold = 0u;
static uint32_t s_accel_hold = 0u;

#if USE_ENCODER
static uint16_t s_enc_last   = 0u;
#endif

static char     s_line[40];             /* OLED 行缓冲 */
static char     s_uart[256];            /* 串口行缓冲 */

/* ============================== 小工具 ============================== */

/**
  * @brief  把定点整数格式化成带小数的字符串
  * @param  v        定点值，例如 253 表示 25.3
  * @param  decimals 小数位数，0 / 1 / 2
  * @note   链接用的是 newlib-nano，没有开 -u _printf_float，%f 打不出来，
  *         所以浮点数一律先转成整数再自己拼字符串
  */
static void FmtFix(char *dst, int32_t v, uint8_t decimals)
{
  int32_t a = (v < 0) ? -v : v;

  if (v < 0)
  {
    *dst++ = '-';
  }

  if (decimals == 0u)
  {
    (void)sprintf(dst, "%d", (int)a);
  }
  else if (decimals == 1u)
  {
    (void)sprintf(dst, "%d.%d", (int)(a / 10), (int)(a % 10));
  }
  else
  {
    (void)sprintf(dst, "%d.%02d", (int)(a / 100), (int)(a % 100));
  }
}

/* ============================== MPU6050 ============================== */

/**
  * @brief  上电零偏标定：车静止时前向轴的平均读数当作零点
  * @note   模块没放平、车停在坡上都会带来直流偏置，不扣掉的话阈值判定就不准
  */
static float MPU_CalibrateForward(void)
{
  MPU6050_Raw_t raw;
  MPU6050_Data_t dat;
  float sum = 0.0f;
  uint8_t ok = 0u;

  for (uint8_t i = 0u; i < ACCEL_CAL_SAMPLES; i++)
  {
    if (MPU6050_ReadAll(&raw))
    {
      MPU6050_ToPhysical(&raw, &dat);
      sum += dat.accel_g[MPU_FWD_AXIS];
      ok++;
    }
    osDelay(10);
  }

  return (ok > 0u) ? (sum / (float)ok) : 0.0f;
}

/**
  * @brief  用一次 MPU6050 读数更新急刹车 / 急加速标志位
  * @param  dat    本次物理量读数
  * @param  offset 上电标定出来的前向轴零偏
  * @param  flags  输出：把 FLAG_BRAKE / FLAG_ACCEL 或进去
  */
static void MPU_UpdateFlags(const MPU6050_Data_t *dat, float offset, uint8_t *flags)
{
  float fwd;

  /* 扣零偏 + 按安装方向取符号，得到「车向前加速」为正的加速度 */
  fwd = (dat->accel_g[MPU_FWD_AXIS] - offset) * (float)MPU_FWD_SIGN;

  /* 一阶低通，滤掉路面抖动 */
  s_fwd_lpf += ACCEL_LPF_ALPHA * (fwd - s_fwd_lpf);

  /* ---- 急刹车 ---- */
  if (s_fwd_lpf < BRAKE_THRESH_G)
  {
    if (s_brake_cnt < FLAG_CONFIRM_CNT) { s_brake_cnt++; }
  }
  else
  {
    s_brake_cnt = 0u;
  }

  if (s_brake_cnt >= FLAG_CONFIRM_CNT)
  {
    s_brake_hold = FLAG_HOLD_MS;
  }

  if (s_brake_hold > 0u)
  {
    *flags |= FLAG_BRAKE;
    s_brake_hold = (s_brake_hold > SENSOR_PERIOD_MS) ? (s_brake_hold - SENSOR_PERIOD_MS) : 0u;
  }

  /* ---- 急加速 ---- */
  if (s_fwd_lpf > ACCEL_THRESH_G)
  {
    if (s_accel_cnt < FLAG_CONFIRM_CNT) { s_accel_cnt++; }
  }
  else
  {
    s_accel_cnt = 0u;
  }

  if (s_accel_cnt >= FLAG_CONFIRM_CNT)
  {
    s_accel_hold = FLAG_HOLD_MS;
  }

  if (s_accel_hold > 0u)
  {
    *flags |= FLAG_ACCEL;
    s_accel_hold = (s_accel_hold > SENSOR_PERIOD_MS) ? (s_accel_hold - SENSOR_PERIOD_MS) : 0u;
  }
}

/* ============================== 车速计算 ============================== */
/**
  * @brief  用 TIM3 编码器这段时间的计数增量算出车速和转速
  * @param  speed_kmh 输出：车速 km/h
  * @param  rpm       输出：车轮转速 rpm
  */
static void Encoder_GetSpeed(uint8_t *speed_kmh, uint16_t *rpm)
{
#if USE_ENCODER
  uint16_t now   = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
  /* 转成 int16_t 做差，计数器 16 位溢出也能算对（只要一个周期内增量 < 32768）*/
  int16_t  delta = (int16_t)(now - s_enc_last);
  float    kmh;
  float    wheel_rps;

  s_enc_last = now;

  /* 死区：静止或极低速时编码器只抖一两个计数，别当成在动 */
  if ((delta <= ENCODER_DEADBAND_CNT) && (delta >= -ENCODER_DEADBAND_CNT))
  {
    delta = 0;
  }

  /* 计数增量 -> 本周期行驶距离(km) -> km/h */
  kmh = ((float)delta * KM_PER_COUNT) / ((float)SENSOR_PERIOD_MS / 3600000.0f);

  /* 倒车时也上报速度大小 */
  if (kmh < 0.0f) { kmh = -kmh; }
  *speed_kmh = (kmh > 255.0f) ? 255u : (uint8_t)(kmh + 0.5f);

  /* 计数增量 -> 车轮每秒转数 -> rpm */
  wheel_rps = ((float)((delta < 0) ? -delta : delta) / (float)COUNTS_PER_WHEEL_REV)
              / ((float)SENSOR_PERIOD_MS / 1000.0f);
  *rpm = (uint16_t)(wheel_rps * 60.0f + 0.5f);
#else
  /* 编码器还没接，发固定值 */
  (void)speed_kmh;
  (void)rpm;
  *speed_kmh = (uint8_t)SPEED_FIXED_KMH;
  *rpm       = (uint16_t)RPM_FIXED;
#endif
}

/* ============================== OLED 显示 ============================== */
static void Sensor_ShowOled(const App_Report_t *r)
{
  char ax[12], ay[12], az[12];
  char gx[12], gy[12], gz[12];
  char ts[12], hs[12], ps[12];

  FmtFix(ts, r->temp_x10, 1);
  FmtFix(hs, r->humi_x10, 1);
  FmtFix(ps, r->press_x10, 1);
  FmtFix(ax, r->accel_x100[0], 1);
  FmtFix(ay, r->accel_x100[1], 1);
  FmtFix(az, r->accel_x100[2], 1);
  FmtFix(gx, r->gyro_dps[0], 0);
  FmtFix(gy, r->gyro_dps[1], 0);
  FmtFix(gz, r->gyro_dps[2], 0);

  OLED_NewFrame();

  /* 行 0：温度 / 湿度 */
  (void)snprintf(s_line, sizeof(s_line), "T:%sC H:%s%%", ts, hs);
  OLED_PrintASCIIString(0, 0, s_line, &afont8x6, OLED_COLOR_NORMAL);

  /* 行 1：车速 / 转速 */
  (void)snprintf(s_line, sizeof(s_line), "V:%3dkm/h R:%5u", (int)r->speed_kmh, (unsigned)r->rpm);
  OLED_PrintASCIIString(0, 8, s_line, &afont8x6, OLED_COLOR_NORMAL);

  /* 行 2：大气压 */
  (void)snprintf(s_line, sizeof(s_line), "P:%skPa", ps);
  OLED_PrintASCIIString(0, 16, s_line, &afont8x6, OLED_COLOR_NORMAL);

  /* 行 3：三轴加速度 g */
  (void)snprintf(s_line, sizeof(s_line), "A%s %s %s", ax, ay, az);
  OLED_PrintASCIIString(0, 24, s_line, &afont8x6, OLED_COLOR_NORMAL);

  /* 行 4：三轴角速度 dps */
  (void)snprintf(s_line, sizeof(s_line), "G%s %s %s", gx, gy, gz);
  OLED_PrintASCIIString(0, 32, s_line, &afont8x6, OLED_COLOR_NORMAL);

  /* 行 5：两路电位器 */
  (void)snprintf(s_line, sizeof(s_line), "POT1:%3u POT2:%3u", (unsigned)r->pot1, (unsigned)r->pot2);
  OLED_PrintASCIIString(0, 40, s_line, &afont8x6, OLED_COLOR_NORMAL);

  /* 行 6 / 7：D7 标志位 */
  OLED_PrintASCIIString(0, 48, "BRK ACC BZ  L1  L2", &afont8x6, OLED_COLOR_NORMAL);
  (void)snprintf(s_line, sizeof(s_line), " %c   %c   %c   %c   %c",
                 (r->flags & FLAG_BRAKE)  ? '1' : '0',
                 (r->flags & FLAG_ACCEL)  ? '1' : '0',
                 (r->flags & FLAG_BUZZER) ? '1' : '0',
                 (r->flags & FLAG_LED1)   ? '1' : '0',
                 (r->flags & FLAG_LED2)   ? '1' : '0');
  OLED_PrintASCIIString(0, 56, s_line, &afont8x6, OLED_COLOR_NORMAL);

  OLED_ShowFrame();
}

/* ============================== 串口打印 ============================== */
static void Sensor_PrintUart(const App_Report_t *r, uint32_t cycle_ms)
{
  App_CanStat_t cs;
  char ts[12], hs[12], ps[12];
  char a0[12], a1[12], a2[12];
  char g0[12], g1[12], g2[12];

  FmtFix(ts, r->temp_x10, 1);
  FmtFix(hs, r->humi_x10, 1);
  FmtFix(ps, r->press_x10, 1);
  FmtFix(a0, r->accel_x100[0], 2);
  FmtFix(a1, r->accel_x100[1], 2);
  FmtFix(a2, r->accel_x100[2], 2);
  FmtFix(g0, r->gyro_dps[0], 0);
  FmtFix(g1, r->gyro_dps[1], 0);
  FmtFix(g2, r->gyro_dps[2], 0);
  App_CanStat_Get(&cs);

  (void)snprintf(s_uart, sizeof(s_uart),
                 "T=%sC H=%s%% P=%skPa V=%ukm/h R=%urpm "
                 "A=(%s,%s,%s)g G=(%s,%s,%s)dps "
                 "POT=(%u,%u) F=0x%02X SEN=0x%02X CAN=%lu/%lu/%lu/%lu "
                 "CYC=%lums%s%s\r\n",
                 ts, hs, ps,
                 (unsigned)r->speed_kmh, (unsigned)r->rpm,
                 a0, a1, a2, g0, g1, g2,
                 (unsigned)r->pot1, (unsigned)r->pot2,
                 (unsigned)r->flags, (unsigned)r->online,
                 (unsigned long)cs.tx_ok, (unsigned long)cs.tx_fail,
                 (unsigned long)cs.rx_ok, (unsigned long)cs.err,
                 (unsigned long)cycle_ms,
                 (r->flags & FLAG_BRAKE) ? " <<BRAKE" : "",
                 (r->flags & FLAG_ACCEL) ? " <<ACCEL" : "");

  /* printf 最终走 main.c 里的 _write() -> HAL_UART_Transmit(&huart1) */
  (void)printf("%s", s_uart);
}

/* ============================== 任务主体 ============================== */
void StartSensor(void *argument)
{
  App_Report_t rep;
  MPU6050_Raw_t raw;
  MPU6050_Data_t dat;
  float    temp_c   = 0.0f;
  float    humi     = 0.0f;
  float    fwd_offset = 0.0f;
  uint8_t  mpu_ok;
  uint8_t  sht_ok;
  uint32_t lastWake;
  uint32_t lastCmdCount = 0u;
  uint32_t cycleStart;
  uint32_t cyclePrev;
  uint32_t cycle_ms    = 0u;
  char     offs[12];

  (void)argument;

  /* ---------- 上电初始化（此时调度器已经在跑了） ---------- */

  /* OLED 上电比单片机慢，等它稳定 */
  osDelay(20);
  OLED_Init();

  mpu_ok = MPU6050_Init();
  if (mpu_ok)
  {
    /* 车要停稳再标定，这两百毫秒内别动车 */
    fwd_offset = MPU_CalibrateForward();
  }

#if USE_ENCODER
  /* 启动 TIM3 编码器接口。改成 USE_ENCODER=1 之后这里会自动生效 */
  (void)HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
  s_enc_last = (uint16_t)__HAL_TIM_GET_COUNTER(&htim3);
#endif

  FmtFix(offs, (int32_t)(fwd_offset * 100.0f), 2);

  (void)printf("\r\n=== F103 CAN Node: Sensor Task ===\r\n");
  (void)printf("MPU6050: %s   (fwd axis=%d offset=%sg)\r\n",
               mpu_ok ? "OK" : "NOT FOUND", MPU_FWD_AXIS, offs);
  (void)printf("SHT30  : probing...\r\n");
  (void)printf("CAN    : 0x%03X report / 0x%03X control, 500kbps\r\n",
               (unsigned)CAN_ID_REPORT, (unsigned)CAN_ID_CONTROL);
  (void)printf("----------------------------------\r\n");

  lastWake  = osKernelGetTickCount();
  cyclePrev = lastWake;

  for (;;)
  {
    /* 量一下上一轮实际跑了多久。正常应该是 200ms；如果远大于 200，
       说明某个 I2C 操作在等超时（传感器/OLED 没接或者总线挂了）。 */
    cycleStart = osKernelGetTickCount();
    cycle_ms   = (uint32_t)(cycleStart - cyclePrev);
    cyclePrev  = cycleStart;

    /* 每周期重新构造，未采集到的字段保持 0 */
    rep.speed_kmh = 0u;
    rep.rpm       = 0u;
    rep.temp_x10  = (int16_t)(temp_c * 10.0f);
    rep.humi_x10  = (uint16_t)(humi * 10.0f);
    rep.press_x10 = PRESS_FIXED_X10;
    rep.pot1      = POT1_FIXED_VALUE;
    rep.pot2      = POT2_FIXED_VALUE;
    rep.accel_x100[0] = 0; rep.accel_x100[1] = 0; rep.accel_x100[2] = 0;
    rep.gyro_dps[0]   = 0; rep.gyro_dps[1]   = 0; rep.gyro_dps[2]   = 0;
    rep.flags     = 0u;
    rep.online    = 0u;

    /* ---------- 1. SHT30：温度、湿度 ---------- */
    sht_ok = SHT30_GetData(&temp_c, &humi);
    if (sht_ok)
    {
      rep.temp_x10 = (int16_t)(temp_c * 10.0f);
      rep.humi_x10 = (uint16_t)(humi * 10.0f);
      rep.online  |= ONLINE_SHT30;
    }

    /* ---------- 2. MPU6050：加速度、角速度、急刹急加速判定 ---------- */
    if (MPU6050_ReadAll(&raw))
    {
      MPU6050_ToPhysical(&raw, &dat);

      for (uint8_t i = 0u; i < 3u; i++)
      {
        rep.accel_x100[i] = (int16_t)(dat.accel_g[i] * 100.0f);
        rep.gyro_dps[i]   = (int16_t)(dat.gyro_dps[i]);
      }

      MPU_UpdateFlags(&dat, fwd_offset, &rep.flags);
      rep.online |= ONLINE_MPU6050;
    }

    /* ---------- 3. 编码器 -> 车速、转速 ---------- */
    Encoder_GetSpeed(&rep.speed_kmh, &rep.rpm);

    /* ---------- 4. 写共享区，供 CAN / LED 任务使用 ---------- */
    App_Report_Set(&rep);
    /* 取回合并后的版本（D7 的 bit2~bit4 由 LED 任务维护） */
    App_Report_Get(&rep);

    /* ---------- 5. 刷新 OLED + 串口 ---------- */
    Sensor_ShowOled(&rep);
    Sensor_PrintUart(&rep, cycle_ms);

    /* ---------- 6. 指令有变化时补一行提示 ---------- */
    {
      App_Output_t out;
      App_Output_Get(&out);
      if (out.cmd_count != lastCmdCount)
      {
        lastCmdCount = out.cmd_count;
        (void)printf(">>> CMD 0x%02X param=%u  -> LED1=%u LED2=%u BZ=%u PWM=%u%%\r\n",
                     (unsigned)out.last_cmd, (unsigned)out.last_param,
                     (unsigned)out.led1, (unsigned)out.led2,
                     (unsigned)out.buzzer, (unsigned)out.motor_pwm);
      }
    }

    /* ---------- 7. 严格 200ms 周期 ---------- */
    lastWake += SENSOR_PERIOD_MS;
    osDelayUntil(lastWake);
  }
}
