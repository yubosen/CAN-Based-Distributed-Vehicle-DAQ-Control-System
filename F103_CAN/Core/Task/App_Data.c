/**
  ******************************************************************************
  * @file    App_Data.c
  * @brief   三个任务之间的共享数据，用一把互斥锁保护
  ******************************************************************************
  */
#include "App_Data.h"
#include "FreeRTOS.h"           /* configTOTAL_HEAP_SIZE 在这里 */
#include "cmsis_os2.h"
#include <string.h>



/* ============================== 私有变量 ============================== */
static osMutexId_t          s_mtx  = NULL;
static osMessageQueueId_t   s_cmdq = NULL;

static App_Report_t         s_report;   /* 最近一次采集结果   */
static App_Output_t         s_output;   /* 输出口的实际状态   */
static App_CanStat_t        s_canstat;  /* CAN 收发统计       */

#define CMD_QUEUE_LEN       8u          /* 一般不会积压，8 条足够 */

/* ============================== 加解锁 ============================== */
/* 内核还没启动或创建失败时退化成无锁（单任务阶段本来就是安全的） */
static inline void App_Lock(void)
{
  if (s_mtx != NULL)
  {
    osMutexAcquire(s_mtx, osWaitForever);
  }
}

static inline void App_Unlock(void)
{
  if (s_mtx != NULL)
  {
    osMutexRelease(s_mtx);
  }
}

/* ============================== 初始化 ============================== */
void App_Init(void)
{
  s_mtx  = osMutexNew(NULL);
  s_cmdq = osMessageQueueNew(CMD_QUEUE_LEN, sizeof(App_Cmd_t), NULL);

  memset(&s_report, 0, sizeof(s_report));
  memset(&s_output, 0, sizeof(s_output));
  memset(&s_canstat, 0, sizeof(s_canstat));

  /* 默认大气压 101.0 kPa，和上电时电机静止、车速为 0 的初值保持一致 */
  s_report.press_x10 = 1010u;
}

/* ============================== 上报数据 ============================== */
void App_Report_Set(const App_Report_t *r)
{
  if (r == NULL)
  {
    return;
  }

  App_Lock();
  /* bit0/bit1 由 Sensor 任务自己算好一起写进来；
     bit2~bit4 归 LED 任务管，这里不能被覆盖掉 */
  s_report.speed_kmh = r->speed_kmh;
  s_report.rpm       = r->rpm;
  s_report.temp_x10  = r->temp_x10;
  s_report.humi_x10  = r->humi_x10;
  s_report.press_x10 = r->press_x10;
  s_report.pot1      = r->pot1;
  s_report.pot2      = r->pot2;
  memcpy(s_report.accel_x100, r->accel_x100, sizeof(s_report.accel_x100));
  memcpy(s_report.gyro_dps,   r->gyro_dps,   sizeof(s_report.gyro_dps));
  s_report.online    = r->online;
  s_report.flags     = (uint8_t)((s_report.flags & ~(FLAG_BRAKE | FLAG_ACCEL)) |
                                 (r->flags & (FLAG_BRAKE | FLAG_ACCEL)));
  App_Unlock();
}

void App_Report_Get(App_Report_t *r)
{
  if (r == NULL)
  {
    return;
  }

  App_Lock();
  *r = s_report;
  App_Unlock();
}

/* ============================== 标志位 ============================== */
void App_Flag_Set(uint8_t mask)
{
  App_Lock();
  s_report.flags |= (uint8_t)(mask & ~(FLAG_BUZZER | FLAG_LED1 | FLAG_LED2));
  App_Unlock();
}

void App_Flag_Clr(uint8_t mask)
{
  App_Lock();
  s_report.flags &= (uint8_t)~(mask & ~(FLAG_BUZZER | FLAG_LED1 | FLAG_LED2));
  App_Unlock();
}

uint8_t App_Flag_Get(void)
{
  uint8_t flags;

  App_Lock();
  flags = s_report.flags;
  App_Unlock();

  return flags;
}

/* ============================== 输出状态 ============================== */
void App_Output_Set(const App_Output_t *o)
{
  if (o == NULL)
  {
    return;
  }

  App_Lock();
  s_output = *o;
  App_Unlock();
}

void App_Output_Get(App_Output_t *o)
{
  if (o == NULL)
  {
    return;
  }

  App_Lock();
  *o = s_output;
  App_Unlock();
}

/* ============================== 命令队列 ============================== */
void App_Cmd_Send(uint8_t cmd, uint8_t param)
{
  App_Cmd_t c;

  if (s_cmdq == NULL)
  {
    return;
  }

  c.cmd   = cmd;
  c.param = param;

  /* 非阻塞投递；队列满说明 LED 任务被饿死了，丢弃比阻塞 CAN 任务更合适 */
  (void)osMessageQueuePut(s_cmdq, &c, 0u, 0u);
}

uint8_t App_Cmd_Recv(App_Cmd_t *c)
{
  if ((s_cmdq == NULL) || (c == NULL))
  {
    return 0u;
  }

  return (osMessageQueueGet(s_cmdq, c, NULL, 0u) == osOK) ? 1u : 0u;
}

/* ============================== 打包 0x1F0 ============================== */
void App_BuildFrame(uint8_t frame[8])
{
  App_Report_t r;
  uint16_t     rpm10;
  int16_t      temp;

  if (frame == NULL)
  {
    return;
  }

  App_Lock();
  r = s_report;

  /* ---- D7 的 bit2~bit4 上报「执行结果」，直接取输出口的实际状态 ---- */
  r.flags &= (uint8_t)~(FLAG_BUZZER | FLAG_LED1 | FLAG_LED2);
  if (s_output.buzzer) { r.flags |= FLAG_BUZZER; }
  if (s_output.led1)   { r.flags |= FLAG_LED1;   }
  if (s_output.led2)   { r.flags |= FLAG_LED2;   }

  /* 回存，让 OLED / 串口看到的 D7 和 CAN 上发出去的一致 */
  s_report.flags = r.flags;
  App_Unlock();

  /* ---- D0 车速 km/h ---- */
  frame[0] = r.speed_kmh;

  /* ---- D1 转速 / 10（uint8 上限 2550 rpm，超出按满量程截断） ---- */
  rpm10 = (uint16_t)(r.rpm / 10u);
  frame[1] = (rpm10 > 255u) ? 0xFFu : (uint8_t)rpm10;

  /* ---- D2 温度 + 40 偏移 ---- */
  temp = (int16_t)(r.temp_x10 / 10);        /* 先取整到 ℃ */
  temp = (int16_t)(temp + 40);
  if (temp < 0)        { temp = 0;   }
  else if (temp > 255) { temp = 255; }
  frame[2] = (uint8_t)temp;

  /* ---- D3 湿度 % ---- */
  frame[3] = (uint8_t)(r.humi_x10 / 10u);   /* 0~100，天然落在 uint8 内 */

  /* ---- D4 大气压 / 2（kPa），所以上位机那边要乘回 2 ---- */
  frame[4] = (uint8_t)(r.press_x10 / 20u);  /* ×10kPa / 20 = kPa / 2 */

  /* ---- D5 / D6 电位器 ---- */
  frame[5] = r.pot1;
  frame[6] = r.pot2;

  /* ---- D7 标志位 ---- */
  frame[7] = r.flags;
}

/* ============================== CAN 统计 ============================== */
void App_CanStat_Set(const App_CanStat_t *s)
{
  if (s == NULL)
  {
    return;
  }

  App_Lock();
  s_canstat = *s;
  App_Unlock();
}

void App_CanStat_Get(App_CanStat_t *s)
{
  if (s == NULL)
  {
    return;
  }

  App_Lock();
  *s = s_canstat;
  App_Unlock();
}
