/**
  ******************************************************************************
  * @file    SHT30.c
  * @brief   SHT30 温湿度传感器驱动（I2C1）
  ******************************************************************************
  */
#include "SHT30.h"
#include "i2c.h"
#include "cmsis_os2.h"

/* 最近一次读出的原始值 */
static uint16_t s_temperature = 0;
static uint16_t s_humidity    = 0;

/**
  * @brief  计算 CRC 校验值
  * @param  Data 要校验的数据地址
  * @param  Len  要计算的字节数
  * @retval 计算好的 CRC
  * @note   多项式 x^8 + x^5 + x^4 + 1，对应 0x31
  */
static uint8_t Get_CRC(uint8_t *Data, uint8_t Len)
{
  uint8_t SHT30_CRC = 0xFF;                   /* CRC 初值 */

  for (uint8_t i = 0; i < Len; i++)
  {
    SHT30_CRC ^= Data[i];                     /* 把数据信息融入 CRC */
    for (uint8_t j = 0; j < 8; j++)
    {
      if (SHT30_CRC & 0x80)                   /* 取出最高位 */
      {
        SHT30_CRC = (SHT30_CRC << 1) ^ 0x31;  /* 是 1 就左移一位再与 0x31 异或 */
      }
      else
      {
        SHT30_CRC = SHT30_CRC << 1;           /* 是 0 就只左移一位 */
      }
    }
  }
  return SHT30_CRC;
}

/**
  * @brief  单次测量读一次温湿度原始值
  * @retval OK / CMD_ERROR / RECEIVE_ERROR / TEMP_CRC_ERROR / HUM_CRC_ERROR
  */
int Read_SHT30(uint16_t *Temperature, uint16_t *Humidity)
{
  /* 命令 0x2400：失能时钟拉伸 + 高重复性 */
  uint8_t Cmd_Buf[2] = {SHT30_CLOCK_STRETCHING_DISABLE, SHT30_HIGH_REPEATABILITY_DISABLE};
  uint8_t Data_Buf[6];

  /* 发送测量命令 */
  if (HAL_I2C_Master_Transmit(&hi2c1, SHT30_ADDRESS_WRITE, Cmd_Buf, 2, 100) != HAL_OK)
  {
    return CMD_ERROR;
  }

  /* 等测量完成。用 osDelay 让出 CPU，不要用 HAL_Delay 空转 20ms */
  osDelay(20);

  /* 接收数据：温度 2 字节 + CRC 1 字节 + 湿度 2 字节 + CRC 1 字节 */
  if (HAL_I2C_Master_Receive(&hi2c1, SHT30_ADDRESS_READ, Data_Buf, 6, 100) != HAL_OK)
  {
    return RECEIVE_ERROR;
  }

  if (Get_CRC(&Data_Buf[0], 2) != Data_Buf[2])
  {
    return TEMP_CRC_ERROR;
  }
  if (Get_CRC(&Data_Buf[3], 2) != Data_Buf[5])
  {
    return HUM_CRC_ERROR;
  }

  *Temperature = ((uint16_t)Data_Buf[0] << 8) | Data_Buf[1];
  *Humidity    = ((uint16_t)Data_Buf[3] << 8) | Data_Buf[4];

  return OK;
}

/** @brief 原始温度值 -> ℃（T = -45 + 175 * raw / 65535） */
float SHT30_Get_Temp(uint16_t Temp)
{
  return -45.0f + 175.0f * (float)Temp / 65535.0f;
}

/** @brief 原始湿度值 -> %RH（RH = 100 * raw / 65535） */
float SHT30_Get_Hum(uint16_t Hum)
{
  return 100.0f * (float)Hum / 65535.0f;
}

/**
  * @brief  读一次温湿度并换算成物理量
  * @param  Temp 输出：温度 ℃
  * @param  Hum  输出：相对湿度 %
  * @retval 1=成功，0=失败（此时 *Temp / *Hum 保持原值不动）
  */
uint8_t SHT30_GetData(float *Temp, float *Hum)
{
  int Res = Read_SHT30(&s_temperature, &s_humidity);

  if (Res != OK)
  {
    return 0u;
  }

  *Temp = SHT30_Get_Temp(s_temperature);
  *Hum  = SHT30_Get_Hum(s_humidity);

  return 1u;
}
