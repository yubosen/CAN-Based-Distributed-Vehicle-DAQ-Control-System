/**
  ******************************************************************************
  * @file    mpu6050.c
  * @brief   MPU6050 六轴传感器驱动
  ******************************************************************************
  */
#include "mpu6050.h"
#include "i2c.h"

/* ============================== 私有变量 ============================== */
static uint8_t s_addr   = MPU6050_ADDR_AD0_LOW;   /* 探测到的从机地址 */
static uint8_t s_online = 0;                      /* 最近一次通信结果 */

/* ============================== 底层读写 ============================== */
static uint8_t MPU_WriteReg(uint8_t reg, uint8_t value)
{
  return (HAL_I2C_Mem_Write(&hi2c1, s_addr, reg, I2C_MEMADD_SIZE_8BIT,
                            &value, 1, MPU6050_I2C_TIMEOUT) == HAL_OK) ? 1u : 0u;
}

static uint8_t MPU_ReadRegs(uint8_t reg, uint8_t *buf, uint16_t len)
{
  return (HAL_I2C_Mem_Read(&hi2c1, s_addr, reg, I2C_MEMADD_SIZE_8BIT,
                           buf, len, MPU6050_I2C_TIMEOUT) == HAL_OK) ? 1u : 0u;
}

/* ============================== 接口实现 ============================== */
uint8_t MPU6050_ReadID(uint8_t *id)
{
  if (id == NULL)
  {
    return 0u;
  }

  return MPU_ReadRegs(MPU6050_REG_WHO_AM_I, id, 1u);
}

uint8_t MPU6050_Init(void)
{
  uint8_t id = 0u;

  s_online = 0u;
  s_addr   = MPU6050_ADDR_AD0_LOW;

  /* ---- 1. 探测器件：先按 AD0 接地试，不通再试 AD0 接 VCC ---- */
  if (!MPU6050_ReadID(&id) || (id != MPU6050_WHO_AM_I_VALUE))
  {
    s_addr = MPU6050_ADDR_AD0_HIGH;
    if (!MPU6050_ReadID(&id) || (id != MPU6050_WHO_AM_I_VALUE))
    {
      return 0u;                               /* 没找到器件 */
    }
  }

  /* ---- 2. 软复位，清掉上电残留的配置 ---- */
  if (!MPU_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x80)) { return 0u; }
  HAL_Delay(50);                               /* 复位需要一点时间 */

  /* ---- 3. 唤醒并把时钟源切到 X 轴陀螺 PLL（CLKSEL=1），比内部 8M RC 准 ---- */
  if (!MPU_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x01)) { return 0u; }
  HAL_Delay(10);

  /* ---- 4. 采样率 = 1kHz / (1 + SMPLRT_DIV) = 125Hz ---- */
  if (!MPU_WriteReg(MPU6050_REG_SMPLRT_DIV, 0x07)) { return 0u; }

  /* ---- 5. 数字低通滤波 DLPF_CFG=3：加速度 44Hz / 陀螺 42Hz，延时 4.9ms ----
   *      急刹车判定需要保留冲击的高频分量，不要设成 5Hz（延时 19ms 会漏掉） */
  if (!MPU_WriteReg(MPU6050_REG_CONFIG, 0x03)) { return 0u; }

  /* ---- 6. 陀螺量程 ±2000 dps（16.4 LSB/(°/s)） ---- */
  if (!MPU_WriteReg(MPU6050_REG_GYRO_CONFIG, 0x18)) { return 0u; }

  /* ---- 7. 加速度量程 ±2g（16384 LSB/g），分辨率最高 ---- */
  if (!MPU_WriteReg(MPU6050_REG_ACCEL_CONFIG, 0x00)) { return 0u; }

  s_online = 1u;
  return 1u;
}

uint8_t MPU6050_ReadAll(MPU6050_Raw_t *raw)
{
  uint8_t buf[14];

  if (raw == NULL)
  {
    return 0u;
  }

  /* 0x3B~0x48 一次读完，保证加速度、温度、角速度来自同一采样时刻 */
  if (!MPU_ReadRegs(MPU6050_REG_ACCEL_XOUT_H, buf, sizeof(buf)))
  {
    s_online = 0u;
    return 0u;
  }

  raw->accel[0] = (int16_t)(((uint16_t)buf[0]  << 8) | buf[1]);
  raw->accel[1] = (int16_t)(((uint16_t)buf[2]  << 8) | buf[3]);
  raw->accel[2] = (int16_t)(((uint16_t)buf[4]  << 8) | buf[5]);
  raw->temp     = (int16_t)(((uint16_t)buf[6]  << 8) | buf[7]);
  raw->gyro[0]  = (int16_t)(((uint16_t)buf[8]  << 8) | buf[9]);
  raw->gyro[1]  = (int16_t)(((uint16_t)buf[10] << 8) | buf[11]);
  raw->gyro[2]  = (int16_t)(((uint16_t)buf[12] << 8) | buf[13]);

  s_online = 1u;
  return 1u;
}

void MPU6050_ToPhysical(const MPU6050_Raw_t *raw, MPU6050_Data_t *out)
{
  uint8_t i;

  if ((raw == NULL) || (out == NULL))
  {
    return;
  }

  for (i = 0u; i < 3u; i++)
  {
    out->accel_g[i]  = (float)raw->accel[i] / MPU6050_ACCEL_LSB_PER_G;
    out->gyro_dps[i] = (float)raw->gyro[i]  / MPU6050_GYRO_LSB_PER_DPS;
  }

  /* 数据手册公式：Temp(℃) = raw / 340 + 36.53 */
  out->temp_c = (float)raw->temp / 340.0f + 36.53f;
}

uint8_t MPU6050_IsOnline(void)
{
  return s_online;
}
