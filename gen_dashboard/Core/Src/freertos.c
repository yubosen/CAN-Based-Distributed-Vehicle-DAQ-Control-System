/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
#include "stdio.h"
#include "debug_uart.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lvgl.h"
#include "lv_port/lv_port_disp.h"
#include "ui/car_dashboard.h"
#include "can_test.h"
#include "ui/can_obd.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for Task_can */
osThreadId_t Task_canHandle;
const osThreadAttr_t Task_can_attributes = {
  .name = "Task_can",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for Task_lvgl */
osThreadId_t Task_lvglHandle;
const osThreadAttr_t Task_lvgl_attributes = {
  .name = "Task_lvgl",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityNormal1,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void task_can(void *argument);
void task_lvgl(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of Task_can */
  Task_canHandle = osThreadNew(task_can, NULL, &Task_can_attributes);

  /* creation of Task_lvgl */
  Task_lvglHandle = osThreadNew(task_lvgl, NULL, &Task_lvgl_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_task_can */
/**
  * @brief  Function implementing the Task_can thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_task_can */
__weak void task_can(void *argument)
{
  /* USER CODE BEGIN task_can */
  uint32_t tick = 0;        /* 20ms 计数 */
  uint8_t  pid_idx = 0;     /* 当前轮询到哪个 PID */
  uint32_t rx_id;
  uint8_t  rx_data[8];
  uint8_t  rx_dlc;
  uint16_t hb = 0;          /* 心跳计数 */
  static uint32_t last_rx = 0;   /* 上次收到有效 0x7E8 响应的时间戳 */
  /* static float sim_t = 0;  模拟数据已屏蔽 */

  debug_printf("[DBG] can task enter");

  /* CAN OBD 轮询主逻辑（以下每 20ms 循环一次）：
   *  ① 每 200ms 发一帧 0x7DF 请求（轮询 6 个 PID）
   *  ② 轮询接收缓冲区，解析 ECU 响应 0x7E8 更新 g_car
   *  ③ 心跳日志（调试用，每 1s 一条） */
  for(;;)
  {
    osDelay(20);
    tick++;

    /* ① 每 200ms 发送 0x7DF OBD 请求帧 */
    if ((tick % 10) == 0)
    {
      uint8_t frame[8];
      uint8_t pid = obd_pid_list[pid_idx];
      /* OBD-II 标准请求帧: 02 01 PID 00 00 00 00 00 */
      frame[0] = 0x02; frame[1] = 0x01; frame[2] = pid;
      frame[3] = frame[4] = frame[5] = frame[6] = frame[7] = 0x00;
      {
        static uint32_t txdbg = 0;
        int txret = CAN_Test_Send(OBD_REQUEST_ID, frame, 8);
        if ((++txdbg % 10) == 1)
          debug_printf("[DIAG] TX 0x7DF pid=0x%02X ret=%d", pid, txret);
      }
      pid_idx = (pid_idx + 1) % OBD_PID_COUNT;
    }

    /* ② 轮询接收缓冲区：按帧 ID 分发
     *    0x7E8 -> OBD 解析更新 g_car
     *    0x1F0 -> F103 传感器数据解析（obd_parse_frame 内处理）
     *    0x1D0 -> 语音 AI 节点事件（小智对话窗口） */
    while (CAN_Test_GetRx(&rx_id, rx_data, &rx_dlc))
    {
      if (rx_id == CAN_VOICE_UP_ID)
      {
        can_handle_voice_frame(rx_id, rx_data, rx_dlc);
      }
      else
      {
        obd_parse_frame(rx_id, rx_data, rx_dlc);
      }
      last_rx = HAL_GetTick();   /* 收到真实数据，记录时间戳 */
    }

    /* ③ 模拟数据兜底：2 秒没收到上位机响应就自动生成驾驶数据（仪表盘永远动态） */
    /* 模拟数据兜底已按用户要求屏蔽（区分真实 CAN 与软件模拟）；需恢复时取消下方注释 */
    /*
    if (HAL_GetTick() - last_rx > 2000)
    {
      car_simulate(sim_t);
      sim_t += 0.02f;
    }
    */

    /* ④ 心跳日志 */
    if (++hb >= 50) { hb = 0; debug_printf("[DBG] can running"); }
  }
  /* USER CODE END task_can */
}

/* USER CODE BEGIN Header_task_lvgl */
/**
* @brief Function implementing the Task_lvgl thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_task_lvgl */
__weak void task_lvgl(void *argument)
{
  /* USER CODE BEGIN task_lvgl */
  debug_printf("[DBG] lvgl task enter");
  /* LVGL 主循环：刷新仪表盘 + 处理 LVGL 定时器（CAN 请求/告警/驾驶分析） */
  for(;;)
  {
    if (dashboard_is_ready() && g_cur_page == PAGE_DASHBOARD)
    {
      dashboard_update();       /* 仪表盘逐帧更新 */
    }
    lv_timer_handler();         /* LVGL 任务处理：刷新屏幕 + 运行 LVGL 定时器 */
    osDelay(20);
    {
        static uint16_t cnt = 0;
        if (++cnt >= 50) { cnt = 0; debug_printf("[DBG] lvgl running"); }
    }                /* 20ms 周期 ~ 50fps */
  }
  /* USER CODE END task_lvgl */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */