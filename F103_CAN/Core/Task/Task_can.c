/**
  ******************************************************************************
  * @file    Task_can.c
  * @brief   CAN 收发任务
  ******************************************************************************
  * 以 10ms 为节拍轮询：
  *   - 每 100ms（10 拍）通过 0x1F0 发一帧 8 字节采集数据给主控
  *   - 随时接收主控下发的 0x1E0 控制帧，D0=命令码 D1=参数，
  *     解析后丢给 LED 任务去执行
  ******************************************************************************
  */
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "task.h"
#include "main.h"
#include "can.h"

#include "App_Data.h"

/* ============================== 时序参数 ============================== */
#define CAN_TASK_PERIOD_MS      10u     /* 轮询节拍（接收用，越小命令响应越快） */
#define CAN_REPORT_PERIOD_MS    100u    /* 0x1F0 的发送周期，按系统节拍计时 */

/* ============================== 私有变量 ============================== */
static App_CanStat_t s_stat;

/* ============================== 初始化 ============================== */
/**
  * @brief  配置滤波器并启动 CAN
  * @note   滤波器配成「全通过」：报文量很小，先都收进来再按 ID 判断，
  *         等以后总线忙了再按 ID 收窄
  */
static uint8_t CAN_HardwareStart(void)
{
  CAN_FilterTypeDef filter = {0};

  filter.FilterBank           = 0u;
  filter.FilterMode           = CAN_FILTERMODE_IDMASK;
  filter.FilterScale          = CAN_FILTERSCALE_32BIT;
  filter.FilterIdHigh         = 0x0000u;
  filter.FilterIdLow          = 0x0000u;
  filter.FilterMaskIdHigh     = 0x0000u;   /* 掩码全 0 = 全通过 */
  filter.FilterMaskIdLow      = 0x0000u;
  filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  filter.FilterActivation     = ENABLE;
  filter.SlaveStartFilterBank = 14u;       /* 单 CAN 的 F103 用不到，填默认值 */

  if (HAL_CAN_ConfigFilter(&hcan, &filter) != HAL_OK)
  {
    return 0u;
  }

  if (HAL_CAN_Start(&hcan) != HAL_OK)
  {
    return 0u;
  }

  return 1u;
}

/* ============================== 接收处理 ============================== */
/**
  * @brief  把 FIFO0 里的报文全部取出来并解析控制命令
  */
static void CAN_PollReceive(void)
{
  CAN_RxHeaderTypeDef rx;
  uint8_t data[8];

  while (HAL_CAN_GetRxFifoFillLevel(&hcan, CAN_RX_FIFO0) > 0u)
  {
    if (HAL_CAN_GetRxMessage(&hcan, CAN_RX_FIFO0, &rx, data) != HAL_OK)
    {
      break;
    }

    s_stat.rx_ok++;

    /* 只认标准帧 0x1E0，且至少要有 D0/D1 两个字节 */
    if ((rx.IDE == CAN_ID_STD) && (rx.StdId == CAN_ID_CONTROL) && (rx.DLC >= 2u))
    {
      App_Cmd_Send(data[0], data[1]);
    }
  }
}

/* ============================== 发送 ============================== */
/**
  * @brief  发一帧 0x1F0 数据帧
  */
static void CAN_SendReport(void)
{
  CAN_TxHeaderTypeDef tx;
  uint32_t mailbox;
  uint8_t  frame[8];

  tx.StdId              = CAN_ID_REPORT;
  tx.ExtId              = 0u;
  tx.IDE                = CAN_ID_STD;
  tx.RTR                = CAN_RTR_DATA;
  tx.DLC                = 8u;
  tx.TransmitGlobalTime = DISABLE;

  App_BuildFrame(frame);

  /* 三个发送邮箱都满了，说明总线没被应答（比如只接了板子没接上位机）。
     先全部撤销再重发，否则新数据永远挤不进去。 */
  if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan) == 0u)
  {
    (void)HAL_CAN_AbortTxRequest(&hcan, CAN_TX_MAILBOX0 | CAN_TX_MAILBOX1 | CAN_TX_MAILBOX2);
  }

  /* 注意：返回 HAL_OK 只代表「帧成功放进了发送邮箱」，
     不代表总线上有节点应答它。总线上没有别的节点时，帧会一直重发，
     邮箱很快被占满，然后被上面的 AbortTxRequest 清掉。
     所以 tx_ok 增长 ≠ CAN 通信正常，总线通不通必须看上位机有没有收到。 */
  if (HAL_CAN_AddTxMessage(&hcan, &tx, frame, &mailbox) == HAL_OK)
  {
    s_stat.tx_ok++;
  }
  else
  {
    s_stat.tx_fail++;
  }
}

/* ============================== 任务主体 ============================== */
void StartCAN(void *argument)
{
  uint32_t lastWake;
  uint32_t lastSend;
  uint32_t now;
  uint16_t lastError = 0u;
  uint8_t  started = 0u;

  (void)argument;

  /* 上电就尝试启动，失败也不卡死，后面每拍都会重试 */
  started = CAN_HardwareStart();

  lastWake = osKernelGetTickCount();
  lastSend = lastWake;

  for (;;)
  {
    /* ---------- 1. 收控制帧 ---------- */
    if (started)
    {
      CAN_PollReceive();
    }

    /* ---------- 2. 每 100ms 发一帧采集数据 ----------
       用系统节拍判断该不该发，而不是数循环次数：
       数循环次数的写法，一旦循环周期被拉长（比如被优先级更高的任务）
       或被压短（osDelayUntil 追不上时返回立即），发送周期会跟着一起跑偏。 */
    now = osKernelGetTickCount();
    if ((uint32_t)(now - lastSend) >= CAN_REPORT_PERIOD_MS)
    {
      lastSend = now;

      if (!started)
      {
        started = CAN_HardwareStart();      /* 总线上电晚于本节点时自动恢复 */
      }

      if (started)
      {
        CAN_SendReport();
      }
    }

    /* ---------- 3. 统计 CAN 错误（只统计「从正常变成出错」的次数）---------- */
    if (started)
    {
      uint16_t err = (uint16_t)HAL_CAN_GetError(&hcan);
      if ((err != HAL_CAN_ERROR_NONE) && (lastError == HAL_CAN_ERROR_NONE))
      {
        s_stat.err++;
      }
      lastError = err;
    }

    App_CanStat_Set(&s_stat);

    lastWake += CAN_TASK_PERIOD_MS;
    osDelayUntil(lastWake);
  }
}
