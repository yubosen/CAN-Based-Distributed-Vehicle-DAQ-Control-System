/**
 * @file can_test.c
 * @brief CAN1 test driver for STM32F407ZGT6 (Explorer board)
 *
 * - PA11 = CAN1_RX, PA12 = CAN1_TX (AF9), via P5 jumper to onboard
 *   SIT1050T/TJA1050 transceiver, then to terminal CAN1_H / CAN1_L
 * - Bitrate 500 kbps from APB1 42 MHz:
 *      Prescaler=6, BS1=11TQ, BS2=2TQ, SJW=1TQ  -> 42e6/(6*14) = 500000
 * - RX FIFO0 interrupt stores frames in a small ring buffer
 * - TX uses mailbox with AutoRetransmission
 */
#include "stm32f4xx_hal.h"
#include "can_test.h"
#include "debug_uart.h"

extern CAN_HandleTypeDef hcan1;   /* CubeMX can.c 定义（MX_CAN1_Init 初始化）*/
static CAN_FilterTypeDef  sfilter;

#define RX_RING_SIZE 16
typedef struct {
    uint32_t id;
    uint8_t  data[8];
    uint8_t  dlc;
} can_rx_entry_t;

static can_rx_entry_t    rx_ring[RX_RING_SIZE];
static volatile uint8_t  rx_head;
static volatile uint8_t  rx_tail;

/* ------------------------------------------------------------------ */
void CAN_Test_Init(void)
{
    /* GPIO(PA11/PA12 AF9)、CAN1 外设参数(500kbps)、NVIC 中断
     * 已由 CubeMX 配置：MX_GPIO_Init() / MX_CAN1_Init() / HAL_CAN_MspInit()
     * 此处只做 CubeMX 不生成的部分：滤波器 + 中断通知 + 启动 */

    /* accept-all filter on FIFO0 */
    sfilter.FilterBank           = 0;
    sfilter.FilterMode           = CAN_FILTERMODE_IDMASK;
    sfilter.FilterScale          = CAN_FILTERSCALE_32BIT;
    sfilter.FilterIdHigh         = 0x0000;
    sfilter.FilterIdLow          = 0x0000;
    sfilter.FilterMaskIdHigh     = 0x0000;
    sfilter.FilterMaskIdLow      = 0x0000;
    sfilter.FilterFIFOAssignment = CAN_RX_FIFO0;
    sfilter.FilterActivation     = ENABLE;
    HAL_CAN_ConfigFilter(&hcan1, &sfilter);

    /* 中断已在 HAL_CAN_MspInit 使能；此处开通知回调 */
    HAL_CAN_ActivateNotification(&hcan1,
        CAN_IT_RX_FIFO0_MSG_PENDING | CAN_IT_TX_MAILBOX_EMPTY | CAN_IT_ERROR);

    HAL_CAN_Start(&hcan1);

    debug_printf("[CAN] CAN1 init OK @500kbps (PA11/PA12, TJA1050)");
}

/* ------------------------------------------------------------------ */
int CAN_Test_Send(uint32_t id, const uint8_t *data, uint8_t dlc)
{
    CAN_TxHeaderTypeDef tx = {0};
    uint32_t mailbox = 0;
    uint8_t  buf[8];
    uint8_t  i;

    tx.StdId = id;
    tx.IDE   = CAN_ID_STD;
    tx.RTR   = CAN_RTR_DATA;
    tx.DLC   = (dlc > 8) ? 8 : dlc;

    for (i = 0; i < 8; i++) buf[i] = (i < tx.DLC) ? data[i] : 0;

    if (HAL_CAN_AddTxMessage(&hcan1, &tx, buf, &mailbox) != HAL_OK) {
        return -1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
int CAN_Test_GetRx(uint32_t *id, uint8_t *data, uint8_t *dlc)
{
    if (rx_head == rx_tail) return 0;

    *id   = rx_ring[rx_tail].id;
    *dlc  = rx_ring[rx_tail].dlc;
    {
        uint8_t i;
        for (i = 0; i < 8; i++) data[i] = rx_ring[rx_tail].data[i];
    }
    rx_tail = (uint8_t)((rx_tail + 1) % RX_RING_SIZE);
    return 1;
}

/* ------------------------------------------------------------------ */
/* IRQ handlers -> HAL
 * 娉?锛氫互涓嬩笁涓?涓?鏂?澶勭悊鍑芥暟宸茬敱 CubeMX 鐢熸垚鐨? stm32f4xx_it.c 鎻愪緵锛?
 *     姝ゅ?勪笉鍐嶉噸澶嶅畾涔夛紙鍚﹀垯閾炬帴鎶? L6200E multiply defined锛夈??
 *     涓?鏂?鍏ュ彛缁熶竴璧? stm32f4xx_it.c -> HAL_CAN_IRQHandler -> 鍥炶皟锛?
 *     鎺ユ敹閫昏緫涓嶅彈褰卞搷锛堣?? HAL_CAN_RxFifo0MsgPendingCallback锛夈??
void CAN1_RX0_IRQHandler(void) { HAL_CAN_IRQHandler(&hcan1); }
void CAN1_TX_IRQHandler(void)  { HAL_CAN_IRQHandler(&hcan1); }
void CAN1_SCE_IRQHandler(void) { HAL_CAN_IRQHandler(&hcan1); }
*/

/* RX FIFO0 pending callback: store frame into ring */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef rh = {0};
    uint8_t d[8];
    uint8_t next;

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rh, d) != HAL_OK) {
        return;
    }

    next = (uint8_t)((rx_head + 1) % RX_RING_SIZE);
    if (next == rx_tail) return;   /* ring full, drop */

    rx_ring[rx_head].id = (rh.IDE == CAN_ID_STD) ? rh.StdId : rh.ExtId;
    rx_ring[rx_head].dlc = rh.DLC;
    {
        uint8_t i;
        for (i = 0; i < 8; i++) rx_ring[rx_head].data[i] = d[i];
    }
    rx_head = next;
}

/* TX complete callback (informational) */
void HAL_CAN_TxMailbox0CompleteCallback(CAN_HandleTypeDef *hcan)
{
    (void)hcan;
}

/* Error callback */
void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *hcan)
{
    uint32_t err = HAL_CAN_GetError(hcan);

    if (err & HAL_CAN_ERROR_BOF) {
        debug_printf("[CAN] BUS OFF (check wiring / 120ohm / bitrate)");
    }
    if (err & HAL_CAN_ERROR_ACK) {
        debug_printf("[DIAG] TX no ACK (no node on bus / not connected) err=0x%08lX", (unsigned long)err);
    }
    HAL_CAN_ResetError(hcan);
}
