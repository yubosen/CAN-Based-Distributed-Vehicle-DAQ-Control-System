/**
  ******************************************************************************
  * @file    Task_LED.c
  * @brief   输出执行任务 —— LED1 / LED2 / 蜂鸣器 / 电机 PWM
  ******************************************************************************
  * 20ms 一拍，做两件事：
  *   1. 把 CAN 任务投递过来的控制命令（LED1/LED2/蜂鸣器/电机 PWM）执行到硬件上
  *   2. 读 D7 标志位的 bit0/bit1，急刹车 / 急加速时自动报警
  *
  * 执行优先级（高 -> 低）：
  *   报警（急刹 / 急加速）  >  主控下发的命令
  *   关掉 ALARM_OVERRIDE_OUTPUT 宏就变成纯命令回显
  *
  * 执行完后把实际输出状态写回 App_Data，CAN 任务打包 0x1F0 时
  * 会把 D7 的 bit2~bit4 填成这里的真实结果。
  ******************************************************************************
  */
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "task.h"
#include "main.h"
#include "gpio.h"
#include "tim.h"

#include "App_Data.h"

/* ============================== 硬件映射 ============================== */
/* 引脚如果在 CubeMX 里改了，只改这里就行 */
#define LED1_PORT       GPIOA
#define LED1_PIN        GPIO_PIN_6

#define LED2_PORT       GPIOA
#define LED2_PIN        GPIO_PIN_7

#define BUZZER_PORT     GPIOA
#define BUZZER_PIN      GPIO_PIN_8      /* 有源蜂鸣器：高电平响 */

/* 电机 PWM：TIM2_CH1 -> PA0 */
#define MOTOR_HTIM      (&htim2)
#define MOTOR_CHANNEL   TIM_CHANNEL_1

/* ============================== 行为开关 ============================== */
#define LED_TASK_PERIOD_MS      20u
#define ALARM_OVERRIDE_OUTPUT   1u      /* 1=报警时自动控制灯光和蜂鸣器 */

/* 主控失联保护：主控的 alarm_check() 每 500ms 发一帧 0x1E0，所以正常情况
   命令是持续到达的。超过这个时间一帧都没收到，就认为主控挂了/线松了，
   把电机占空比归零——否则车会保持最后的速度一直冲出去。
   只想在台架上手动测电机、不想被它打断的话，把这里改大或者注释掉这段逻辑。 */
#define MOTOR_CMD_TIMEOUT_MS    2000u

/* ============================== 私有变量 ============================== */
static App_Output_t s_cmd;              /* 主控下发的设定值（报警解除后要恢复到这个）*/

/* ============================== 输出执行 ============================== */

/**
  * @brief  设置电机 PWM 占空比
  * @param  percent 0~100
  * @note   占空比按定时器当前的自动重装值折算，所以以后在 CubeMX 里
  *         改 TIM2 的 Prescaler / Counter Period 不需要动这里
  */
static void Motor_SetPwm(uint8_t percent)
{
  uint32_t arr;
  uint32_t pulse;

  if (percent > 100u)
  {
    percent = 100u;
  }

  arr   = (uint32_t)__HAL_TIM_GET_AUTORELOAD(MOTOR_HTIM) + 1u;   /* 一个 PWM 周期的计数 */
  pulse = (uint32_t)(((uint64_t)arr * (uint64_t)percent) / 100u);

  __HAL_TIM_SET_COMPARE(MOTOR_HTIM, MOTOR_CHANNEL, pulse);
}

/**
  * @brief  把一组输出状态写到硬件上
  */
static void Output_Apply(const App_Output_t *o)
{
  HAL_GPIO_WritePin(LED1_PORT,   LED1_PIN,   o->led1   ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED2_PORT,   LED2_PIN,   o->led2   ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, o->buzzer ? GPIO_PIN_SET : GPIO_PIN_RESET);

  Motor_SetPwm(o->motor_pwm);
}

/**
  * @brief  处理一条控制命令
  */
static void Command_Apply(const App_Cmd_t *c, App_Output_t *o)
{
  switch (c->cmd)
  {
    case CMD_LED1:
      o->led1 = (c->param != 0u) ? 1u : 0u;
      break;

    case CMD_LED2:
      o->led2 = (c->param != 0u) ? 1u : 0u;
      break;

    case CMD_BUZZER:
      o->buzzer = (c->param != 0u) ? 1u : 0u;
      break;

    case CMD_MOTOR_PWM:
      o->motor_pwm = (c->param > 100u) ? 100u : c->param;
      break;

    default:
      /* 不认识的命令码直接忽略，但仍然记下来方便串口排查 */
      break;
  }

  o->last_cmd   = c->cmd;
  o->last_param = c->param;
  o->cmd_count++;
}

/* ============================== 任务主体 ============================== */
void StartLED(void *argument)
{
  App_Cmd_t    cmd;
  App_Output_t out;
  uint32_t     lastWake;
  uint32_t     lastCmdTick = 0u;
  uint32_t     now;
  uint8_t      cmdSeen     = 0u;    /* 还没收到过任何命令之前，电机保持停转 */

  (void)argument;

  /* 上电先明确一个已知状态，别停在 CubeMX 生成的默认电平上 */
  s_cmd.led1      = 0u;
  s_cmd.led2      = 0u;
  s_cmd.buzzer    = 0u;
  s_cmd.motor_pwm = 0u;
  s_cmd.last_cmd  = 0u;
  s_cmd.last_param = 0u;
  s_cmd.cmd_count = 0u;

  Output_Apply(&s_cmd);
  App_Output_Set(&s_cmd);

  lastWake = osKernelGetTickCount();

  for (;;)
  {
    now = osKernelGetTickCount();

    /* ---------- 1. 把排队的命令全部执行掉 ---------- */
    while (App_Cmd_Recv(&cmd))
    {
      Command_Apply(&cmd, &s_cmd);
      lastCmdTick = now;
      cmdSeen     = 1u;
    }

    /* ---------- 2. 以主控设定值为基准，再叠加报警覆盖 ---------- */
    out = s_cmd;

    /* ---------- 2b. 主控失联就把电机停掉 ---------- */
    if ((cmdSeen == 0u) || ((uint32_t)(now - lastCmdTick) >= MOTOR_CMD_TIMEOUT_MS))
    {
      out.motor_pwm = 0u;
    }

#if ALARM_OVERRIDE_OUTPUT
    {
      uint8_t flags = App_Flag_Get();

      if ((flags & FLAG_BRAKE) != 0u)
      {
        /* 急刹车：蜂鸣器鸣叫 + 两个 LED 都亮（当刹车灯用） */
        out.buzzer = 1u;
        out.led1   = 1u;
        out.led2   = 1u;
      }
      else if ((flags & FLAG_ACCEL) != 0u)
      {
        /* 急加速：LED1 亮提示 */
        out.led1 = 1u;
      }
      else
      {
        /* 没有报警，保持主控设定值 */
      }
    }
#endif

    /* ---------- 3. 输出并回传执行结果 ---------- */
    Output_Apply(&out);
    App_Output_Set(&out);

    lastWake += LED_TASK_PERIOD_MS;
    osDelayUntil(lastWake);
  }
}
