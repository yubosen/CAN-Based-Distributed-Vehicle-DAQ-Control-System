/**
  ******************************************************************************
  * @file    mpu6050.h
  * @brief   MPU6050 六轴传感器驱动（I2C1，与 SHT30、OLED 共用总线）
  ******************************************************************************
  * 用法：
  *   MPU6050_Raw_t  raw;
  *   MPU6050_Data_t dat;
  *
  *   if (MPU6050_Init())                       // 上电初始化一次
  *   {
  *     if (MPU6050_ReadAll(&raw))              // 一次突发读 14 字节
  *     {
  *       MPU6050_ToPhysical(&raw, &dat);       // 原始值 -> g / dps / ℃
  *     }
  *   }
  ******************************************************************************
  */
#ifndef __MPU6050_H
#define __MPU6050_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* ============================ I2C 从机地址 ============================ */
/* HAL 库要求 8 位格式（7 位地址左移 1 位） */
#define MPU6050_ADDR_AD0_LOW    (0x68 << 1)   /* AD0 接地，绝大多数模块 */
#define MPU6050_ADDR_AD0_HIGH   (0x69 << 1)   /* AD0 接 VCC              */

#define MPU6050_I2C_TIMEOUT     100u          /* ms */

/* ============================== 寄存器 ============================== */
#define MPU6050_REG_SMPLRT_DIV      0x19
#define MPU6050_REG_CONFIG          0x1A
#define MPU6050_REG_GYRO_CONFIG     0x1B
#define MPU6050_REG_ACCEL_CONFIG    0x1C
#define MPU6050_REG_ACCEL_XOUT_H    0x3B   /* 从这里连续 14 字节：        */
                                           /* 加速度 6 + 温度 2 + 角速度 6 */
#define MPU6050_REG_PWR_MGMT_1      0x6B
#define MPU6050_REG_WHO_AM_I        0x75

#define MPU6050_WHO_AM_I_VALUE      0x68

/* ============================== 量程换算 ============================== */
/* 寄存器配置成 ACCEL_CONFIG=0x00(±2g)、GYRO_CONFIG=0x18(±2000dps) 时的灵敏度 */
#define MPU6050_ACCEL_LSB_PER_G     16384.0f   /* LSB/g          */
#define MPU6050_GYRO_LSB_PER_DPS    16.4f      /* LSB/(°/s)      */

/* ============================== 数据结构 ============================== */
/** @brief 原始读数 */
typedef struct
{
  int16_t accel[3];   /* X / Y / Z 加速度原始值 */
  int16_t temp;       /* 温度原始值             */
  int16_t gyro[3];    /* X / Y / Z 角速度原始值 */
} MPU6050_Raw_t;

/** @brief 换算后的物理量 */
typedef struct
{
  float accel_g[3];   /* 加速度，单位 g    */
  float gyro_dps[3];  /* 角速度，单位 °/s  */
  float temp_c;       /* 芯片温度，单位 ℃  */
} MPU6050_Data_t;

/* ============================== 接口 ============================== */

/**
  * @brief  初始化 MPU6050
  * @note   会自动探测 AD0 引脚电平（0x68 / 0x69），并校验 WHO_AM_I，
  *         顺带把时钟源切到 X 轴陀螺 PLL（内部 RC 漂移太大）
  * @retval 1=成功，0=没找到器件或 I2C 通信失败
  */
uint8_t MPU6050_Init(void);

/** @brief 读 WHO_AM_I 寄存器（可用于确认器件是否在线） */
uint8_t MPU6050_ReadID(uint8_t *id);

/** @brief 一次突发读出加速度 + 温度 + 角速度共 14 字节 */
uint8_t MPU6050_ReadAll(MPU6050_Raw_t *raw);

/** @brief 原始值 -> 物理量 */
void    MPU6050_ToPhysical(const MPU6050_Raw_t *raw, MPU6050_Data_t *out);

/** @brief 最近一次通信是否成功（1=在线） */
uint8_t MPU6050_IsOnline(void);

#ifdef __cplusplus
}
#endif

#endif /* __MPU6050_H */
