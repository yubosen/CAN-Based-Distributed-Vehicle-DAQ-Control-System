/**
 * @file debug_uart.c
 * 简易串口调试实现（USART1 PA9=TX，115200 8N1）
 */
#include "debug_uart.h"
#include "stm32f4xx_hal.h"
#include <stdarg.h>

void debug_uart_init(void)
{
    GPIO_InitTypeDef g;

    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    g.Pin = GPIO_PIN_9;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_HIGH;
    g.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &g);

    /* APB2 = 84MHz，BRR = 84e6 / 9600 = 8750 (0x222E) */
    USART1->BRR = 729;              /* 84e6/115200 = 729.17 -> 729 */
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE;

    /* 波特率验证串：0x55 交替 0/1，若收到 "UUUU" 说明波特率正确 */
    {
        int i;
        for (i = 0; i < 16; i++) debug_putc('U');
        debug_puts(" DBG115200\r\n");
    }
}

void debug_putc(char c)
{
    while (!(USART1->SR & USART_SR_TXE));
    USART1->DR = (uint8_t)c;
}

void debug_puts(const char *s)
{
    while (*s) debug_putc(*s++);
}

static void debug_puthex(uint32_t v, int digits)
{
    const char hex[] = "0123456789ABCDEF";
    int i;
    for (i = digits - 1; i >= 0; i--) {
        debug_putc(hex[(v >> (i * 4)) & 0xF]);
    }
}

static void debug_putdec(int32_t v)
{
    char buf[12];
    int i = 0;
    uint32_t u;
    if (v < 0) { debug_putc('-'); u = (uint32_t)(-v); } else { u = (uint32_t)v; }
    do { buf[i++] = (char)('0' + (u % 10)); u /= 10; } while (u);
    while (i > 0) debug_putc(buf[--i]);
}

void debug_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    for (; *fmt; fmt++) {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
                case 's': debug_puts(va_arg(ap, const char *)); break;
                case 'd': debug_putdec(va_arg(ap, int)); break;
                case 'u': debug_putdec((int32_t)va_arg(ap, unsigned int)); break;
                case 'x': debug_puthex(va_arg(ap, unsigned int), 8); break;
                case 'X': debug_puthex(va_arg(ap, unsigned int), 4); break;
                default:  debug_putc(*fmt); break;
            }
        } else {
            debug_putc(*fmt);
        }
    }
    va_end(ap);
    debug_putc('\r');
    debug_putc('\n');
}
