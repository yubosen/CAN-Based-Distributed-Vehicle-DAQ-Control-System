/**
 * @file can_test_main.c
 * @brief STM32F407ZGT6 CAN RX -> UART print (Explorer board)
 *
 * Clock  : HSE 8MHz -> PLL 168MHz (APB1 = 42MHz, APB2 = 84MHz)
 * CAN    : CAN1 @500kbps, PA11/PA12 (P5 jumper), onboard SIT1050T
 *          -> terminal CAN1_H / CAN1_L connect to USBCAN-II analyzer
 * UART   : USART1 PA9(TX)/PA10(RX) 115200 8N1 (onboard CH340)
 *
 * Behavior:
 *   - pure RX mode: any frame received on CAN1 is printed over UART:
 *       [RX#n] ID=xxx DLC=n D0=.. D1=.. ... D7=..
 *
 * To flash: build with build_cli.ps1, program gen_dashboard.hex via DAPLink.
 */
#include "stm32f4xx_hal.h"
#include "debug_uart.h"
#include "can_test.h"

static void SystemClock_Config(void);

/* ------------------------------------------------------------------ */
int main(void)
{
    uint32_t rx_cnt = 0;

    HAL_Init();
    SystemClock_Config();
    debug_uart_init();

    debug_printf("[CAN] F407 CAN1 RX test @500kbps, UART 115200");

    CAN_Test_Init();

    for (;;) {
        uint32_t id;
        uint8_t  d[8];
        uint8_t  dlc;

        /* print every received frame */
        while (CAN_Test_GetRx(&id, d, &dlc) > 0) {
            rx_cnt++;
            debug_printf("[RX#%d] ID=%X DLC=%d D0=%X D1=%X D2=%X D3=%X D4=%X D5=%X D6=%X D7=%X",
                         rx_cnt, id, dlc, d[0], d[1], d[2], d[3],
                         d[4], d[5], d[6], d[7]);
        }

        HAL_Delay(2);
    }
}

/* ------------------------------------------------------------------ */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* HSE 8MHz -> PLL 168MHz */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.HSIState       = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM       = 8;
    RCC_OscInitStruct.PLL.PLLN       = 336;
    RCC_OscInitStruct.PLL.PLLP       = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ       = 7;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        while (1);
    }

    /* SYSCLK=168MHz, HCLK=168MHz, APB1=42MHz, APB2=84MHz */
    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                     | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
        while (1);
    }
}
