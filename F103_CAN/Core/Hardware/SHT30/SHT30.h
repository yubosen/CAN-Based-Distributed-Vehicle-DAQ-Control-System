/**
  ******************************************************************************
  * @file    SHT30.h
  * @brief   SHT30 温湿度传感器驱动（I2C1）
  ******************************************************************************
  * @note    SHT30_GetData() 内部用 osDelay() 等测量完成，
  *          所以只能在 FreeRTOS 任务里调用，不能在调度器启动前调用。
  ******************************************************************************
  */
#ifndef __SHT30_H
#define __SHT30_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"
#include "main.h"

/* ============================== 器件地址 ============================== */
#define SHT30_ADDRESS_WRITE  (0x44 << 1)              /* 0x88 */
#define SHT30_ADDRESS_READ   (((0x44 << 1) | 1))      /* 0x89 */

/* ===================== 单次测量模式命令（命令字 2 字节） ===================== */
/* 时钟拉伸使能 */
#define SHT30_CLOCK_STRETCHING_ENABLE      0x2C   /* MSB */
#define SHT30_HIGH_REPEATABILITY_ENABLE    0x06   /* LSB */
#define SHT30_MEDIUM_REPEATABILITY_ENABLE  0x0D   /* LSB */
#define SHT30_LOW_REPEATABILITY_ENABLE     0x10   /* LSB */

/* 时钟拉伸失能（本项目用这个，配合 osDelay(20) 等测量） */
#define SHT30_CLOCK_STRETCHING_DISABLE     0x24   /* MSB */
#define SHT30_HIGH_REPEATABILITY_DISABLE   0x00   /* LSB */
#define SHT30_MEDIUM_REPEATABILITY_DISABLE 0x0B   /* LSB */
#define SHT30_LOW_REPEATABILITY_DISABLE    0x16   /* LSB */

/* ============================== 返回状态 ============================== */
enum SHT30_States
{
  CMD_ERROR = 0,      /* 测量命令发送失败 */
  RECEIVE_ERROR,      /* 读数据失败       */
  TEMP_CRC_ERROR,     /* 温度 CRC 校验错  */
  HUM_CRC_ERROR,      /* 湿度 CRC 校验错  */
  OK                  /* 成功             */
};

/* ============================== 接口 ============================== */
int   Read_SHT30(uint16_t *Temperature, uint16_t *Humidity);
float SHT30_Get_Temp(uint16_t Temp);
float SHT30_Get_Hum(uint16_t Hum);

/**
  * @brief  读一次温湿度并换算成物理量
  * @retval 1=成功，0=失败
  */
uint8_t SHT30_GetData(float *Temp, float *Hum);

#ifdef __cplusplus
}
#endif

#endif /* __SHT30_H */
