# -*- coding: utf-8 -*-
import sys, io
sys.stdout.reconfigure(encoding='utf-8')

content = '''/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "cmsis_os.h"
#include "can.h"
#include "tim.h"
#include "gpio.h"
#include "fsmc.h"
#include "FreeRTOS.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lvgl.h"
#include "lv_port/lv_port_disp.h"
#include "lv_port/lv_port_indev.h"
#include "lv_port/lcd_fsmc.h"
#include "ui/car_dashboard.h"
#include "can_test.h"
#include "ui/can_obd.h"
#include "ui/flash_score.h"
#include "ui/touch_calibrate.h"
#include "lv_port/debug_uart.h"
#include "lv_port/touch_xpt2046.h"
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

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_FREERTOS_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* OBD-II 请求轮询 PID 列表（板子每 200ms 发 0x7DF 依次请求，上位机应答 0x7E8） */
static const uint8_t obd_pid_list[] = {
    PID_ENGINE_RPM, PID_VEHICLE_SPEED, PID_COOLANT_TEMP,
    PID_BATTERY_VOLT, PID_THROTTLE_POS, PID_ENGINE_LOAD
};

static void can_timer_cb(lv_timer_t * t);
static void alarm_timer_cb(lv_timer_t * t);
static void driving_timer_cb(lv_timer_t * t);

/* 告警检查 / 驾驶分析函数定义在 dashboard_alarm.c / dashboard_driving.c */
extern void alarm_check(void);
extern void driving_analyze(void);
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_CAN1_Init();
  MX_FSMC_Init();
  MX_TIM6_Init();
  /* USER CODE BEGIN 2 */
  debug_uart_init();
  LCD_Init();             /* LCD 初始化（FSMC + 型号识别 + 初始化序列），之后才进入 LVGL */
  LCD_Display_Dir(1);     /* 横屏 320x240（仪表 UI 按 480x320 设计） */

  lv_init();                       /* LVGL 核心初始化 */
  lv_port_disp_init();             /* 显示驱动绑定：FSMC LCD -> LVGL flush */
  lv_port_indev_init();            /* 输入驱动绑定：XPT2046 -> LVGL indev */
  touch_calibrate_check();         /* 触摸校准检查（上电 3 秒按住可强制校准） */
  CAN_Test_Init();                 /* CAN1 初始化: PA11/PA12, 500kbps, 滤波全通 */
  dashboard_init();                /* 仪表盘 UI 构建 */
  debug_printf("[DBG] dashboard init done");

  /* LVGL 定时器：CAN 请求/接收、告警检测、驾驶行为分析 */
  lv_timer_create(can_timer_cb, 20, NULL);      /* CAN: 200ms 发 0x7DF 请求 + 收 0x7E8 解析 */
  lv_timer_create(alarm_timer_cb, 500, NULL);   /* 告警检测 */
  lv_timer_create(driving_timer_cb, 1000, NULL);/* 驾驶行为分析 */
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();
  debug_printf("[DBG] freertos init done");
  debug_printf("[DBG] free heap=%d", (int)xPortGetFreeHeapSize());

  /* Start scheduler */
  osKernelStart();
  debug_printf("[DBG] kernel start");

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/* ---- 车机仪表定时器回调 ---- */

/* CAN 数据定时器：20ms 周期；每 200ms 主动发 0x7DF 请求轮询 PID，
 * 上位机（USBCAN-II/CANTest）收到哪个 PID 就回对应 0x7E8 应答帧，
 * 本回调轮询接收队列并调用 obd_parse_frame 解析更新 g_car。 */
static void can_timer_cb(lv_timer_t * t)
{
    static uint32_t tick = 0;
    static uint8_t pid_idx = 0;
    uint32_t id;
    uint8_t data[8];
    uint8_t dlc;

    tick++;
    if (tick % 10 == 0)   /* 200ms 发一次请求帧 */
    {
        uint8_t frame[8];
        uint8_t pid = obd_pid_list[pid_idx];
        frame[0] = 0x02; frame[1] = 0x01; frame[2] = pid;
        frame[3] = frame[4] = frame[5] = frame[6] = frame[7] = 0x00;
        CAN_Test_Send(OBD_REQUEST_ID, frame, 8);
        pid_idx = (pid_idx + 1) % (sizeof(obd_pid_list) / sizeof(obd_pid_list[0]));
    }

    /* 接收队列轮询：上位机应答帧 0x7E8 -> 解析 -> 更新 g_car 仪表数据 */
    while (CAN_Test_GetRx(&id, data, &dlc))
    {
        obd_parse_frame(id, data, dlc);
    }
}

/* 告警检查定时器：500ms 周期，超速/水温过高/低压/高转速告警弹窗与蜂鸣器 */
static void alarm_timer_cb(lv_timer_t * t)
{
    alarm_check();
}

/* 驾驶行为分析定时器：1s 周期，统计急加速/急刹车等驾驶评分 */
static void driving_timer_cb(lv_timer_t * t)
{
    driving_analyze();
}
/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM2 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM2) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\\r\\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
'''

root = r'C:\Users\COLORFUL\Desktop\cloud_disk\gen_dashboard'
p = root + r'\Core\Src\main.c'
open(p, 'wb').write(content.encode('gbk'))
print('main.c 重写完成（GBK，%d 字节）' % len(content.encode('gbk')))
