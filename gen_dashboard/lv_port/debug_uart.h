/**
 * @file debug_uart.h
 * 简易串口调试（USART1 PA9=TX，115200 8N1，寄存器直驱，不依赖 HAL UART 模块）
 * 探索者板载 USB 串口（CH340）接 USART1，插 USB 线即可在串口助手查看
 */
#ifndef DEBUG_UART_H
#define DEBUG_UART_H

#include <stdint.h>

void debug_uart_init(void);
void debug_putc(char c);
void debug_puts(const char *s);
void debug_printf(const char *fmt, ...);

#endif /* DEBUG_UART_H */
