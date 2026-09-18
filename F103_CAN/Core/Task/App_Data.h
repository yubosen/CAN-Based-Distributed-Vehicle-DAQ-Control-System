/**
  ******************************************************************************
  * @file    App_Data.h
  * @brief   采集节点 —— 三个任务之间的共享数据与 CAN 报文定义
  *          (Sensor 生产 / CAN 收发 / LED 执行)
  ******************************************************************************
  * 数据流：
  *
  *   Sensor 任务 --写--> App_Report_t --+
  *                                      +--> App_BuildFrame() --> CAN 任务发 0x1F0
  *   LED    任务 --写--> App_Output_t --+
  *            ^
  *            |读 D7 标志位(bit0/bit1)      CAN 任务 --收 0x1E0--> App_Cmd 队列 --> LED 任务
  *
  *   所有共享变量都由 App_Data.c 内部的互斥锁保护，调用方不需要自己加锁。
  ******************************************************************************
  */
#ifndef __APP_DATA_H
#define __APP_DATA_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* ============================ CAN 报文 ID ============================ */
#define CAN_ID_REPORT        0x1F0u   /* 采集节点 -> 主控：8 字节数据帧  */
/* 控制帧 ID 必须和主控工程 ui/can_obd.h 里的 CAN_MASTER_CTRL_ID 一致。
   主控实际发的是 0x1E0（不是之前约定的 0x1F1），这里必须跟上，
   否则控制帧会被 CAN_PollReceive() 当无关报文丢掉，LED/蜂鸣器永远不动。 */
#define CAN_ID_CONTROL       0x1E0u   /* 主控 -> 采集节点：控制帧        */

/* ========================= 控制命令码（D0） ========================= */
#define CMD_LED1             0x01u    /* 参数：0=灭  1=亮               */
#define CMD_LED2             0x02u    /* 参数：0=灭  1=亮               */
#define CMD_BUZZER           0x03u    /* 参数：0=关  1=开               */
#define CMD_MOTOR_PWM        0x04u    /* 参数：0~100 对应占空比 %       */

/* ==================== 0x1F0 帧 D7 标志位定义 ==================== */
#define FLAG_BRAKE           (1u << 0)  /* bit0 急刹车（Sensor 任务产生）*/
#define FLAG_ACCEL           (1u << 1)  /* bit1 急加速（Sensor 任务产生）*/
#define FLAG_BUZZER          (1u << 2)  /* bit2 蜂鸣器 实际状态          */
#define FLAG_LED1            (1u << 3)  /* bit3 LED1   实际状态          */
#define FLAG_LED2            (1u << 4)  /* bit4 LED2   实际状态          */

/* ======================= 传感器在线位图 ======================= */
#define ONLINE_MPU6050       (1u << 0)
#define ONLINE_SHT30         (1u << 1)

/* ================== 0x1F0 帧字节含义（共 8 字节） ==================
 *   D0  车速            km/h，无符号整数
 *   D1  转速            转速值 / 10
 *   D2  车内温度        实际温度 + 40 偏移
 *   D3  湿度            相对湿度整数（%）
 *   D4  大气压          气压值 / 2（kPa）
 *   D5  电位器 1        0~255 映射 0~3.3V
 *   D6  电位器 2        0~255 映射 0~3.3V
 *   D7  标志位          见上面 FLAG_xxx
 * =================================================================== */

/**
  * @brief  上报数据（全部为工程值，供 OLED 与串口显示使用）
  * @note   浮点统一用 ×10 / ×100 的定点整数保存，避免 newlib-nano 不支持 %f printf
  */
typedef struct
{
  uint8_t  speed_kmh;       /* 车速  km/h                        */
  uint16_t rpm;             /* 转速  rpm                         */
  int16_t  temp_x10;        /* 温度  ×10 ℃   （253 = 25.3℃）    */
  uint16_t humi_x10;        /* 湿度  ×10 %   （482 = 48.2%）     */
  uint16_t press_x10;       /* 大气压 ×10 kPa（1010 = 101.0kPa） */
  uint8_t  pot1;            /* 电位器 1，0~255                   */
  uint8_t  pot2;            /* 电位器 2，0~255                   */
  int16_t  accel_x100[3];   /* 加速度 ×100 g，X / Y / Z          */
  int16_t  gyro_dps[3];     /* 角速度 dps，X / Y / Z             */
  uint8_t  flags;           /* D7 标志位（bit0/bit1 由 Sensor 维护）*/
  uint8_t  online;          /* ONLINE_xxx 位图                   */
} App_Report_t;

/**
  * @brief  输出口的实际状态（由 LED 任务维护，并直接决定 D7 的 bit2~bit4）
  */
typedef struct
{
  uint8_t  led1;            /* 0=灭 1=亮   */
  uint8_t  led2;            /* 0=灭 1=亮   */
  uint8_t  buzzer;          /* 0=关 1=开   */
  uint8_t  motor_pwm;       /* 0~100 占空比 % */
  uint8_t  last_cmd;        /* 最近一次执行的命令码，仅供显示/打印 */
  uint8_t  last_param;      /* 最近一次执行的参数                 */
  uint32_t cmd_count;       /* 累计执行命令条数，数值变化表示有新命令 */
} App_Output_t;

/**
  * @brief  一条控制命令
  */
typedef struct
{
  uint8_t  cmd;             /* CMD_xxx    */
  uint8_t  param;           /* 参数       */
} App_Cmd_t;

/**
  * @brief  CAN 收发统计（CAN 任务写，Sensor 任务读出来打印，方便现场排查）
  */
typedef struct
{
  uint32_t tx_ok;           /* 成功发出的帧数     */
  uint32_t tx_fail;         /* 发送失败的次数     */
  uint32_t rx_ok;           /* 收到的帧数         */
  uint32_t err;             /* 出现过 CAN 错误状态的次数 */
} App_CanStat_t;


/* ------------------------------ 接口 ------------------------------ */

/** @brief 创建互斥锁与命令队列，必须在 MX_FREERTOS_Init() 里、创建任务之前调用 */
void    App_Init(void);

/** @brief Sensor 任务写入一帧上报数据（会保留已存在的 bit0/bit1 标志） */
void    App_Report_Set(const App_Report_t *r);
/** @brief 取出最近一次上报数据（OLED / 串口显示用） */
void    App_Report_Get(App_Report_t *r);

/** @brief 置位 / 清零 D7 标志位 */
void    App_Flag_Set(uint8_t mask);
void    App_Flag_Clr(uint8_t mask);
/** @brief 读取当前 D7 标志位 */
uint8_t App_Flag_Get(void);

/** @brief LED 任务写入输出口的实际状态 */
void    App_Output_Set(const App_Output_t *o);
/** @brief 取出输出口状态 */
void    App_Output_Get(App_Output_t *o);

/** @brief CAN 任务收到控制帧后投递命令（非阻塞，队列满则丢弃） */
void    App_Cmd_Send(uint8_t cmd, uint8_t param);
/** @brief LED 任务取命令；返回 1=取到，0=队列空 */
uint8_t App_Cmd_Recv(App_Cmd_t *c);

/** @brief 按协议打包 0x1F0 的 8 字节载荷（内部已加锁，含 D7 回填） */
void    App_BuildFrame(uint8_t frame[8]);

/** @brief CAN 任务写入收发统计 */
void    App_CanStat_Set(const App_CanStat_t *s);
/** @brief 取出收发统计 */
void    App_CanStat_Get(App_CanStat_t *s);

#ifdef __cplusplus
}
#endif

#endif /* __APP_DATA_H */
