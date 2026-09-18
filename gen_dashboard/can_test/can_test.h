/**
 * @file can_test.h
 * @brief CAN1 loop/transmit test driver for STM32F407ZGT6 (Explorer board)
 *
 * Pins : PA11 = CAN1_RX, PA12 = CAN1_TX (AF9)
 *        P5 jumper -> onboard SIT1050T/TJA1050 -> terminal CAN1_H / CAN1_L
 * Bitrate : 500 kbps (APB1 = 42 MHz, Prescaler = 6, BS1 = 11TQ, BS2 = 2TQ)
 *
 * Usage:
 *   CAN_Test_Init();                 // init CAN1 + RX interrupt
 *   CAN_Test_Send(0x123, data, 8);   // send one frame
 *   CAN_Test_GetRx(&id, buf, &dlc);  // poll received frames
 */
#ifndef CAN_TEST_H
#define CAN_TEST_H

#include <stdint.h>

void CAN_Test_Init(void);
int  CAN_Test_Send(uint32_t id, const uint8_t *data, uint8_t dlc);
int  CAN_Test_GetRx(uint32_t *id, uint8_t *data, uint8_t *dlc);

#endif /* CAN_TEST_H */
