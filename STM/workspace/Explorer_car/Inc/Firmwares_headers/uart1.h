#ifndef UART1_H
#define UART1_H

#include <stdint.h>


/*
 * USART1
 *
 * PA9  = TX
 * PA10 = RX
 *
 * Zybo communication
 */

void zybo_uart_init(void);

void zybo_uart_transmit(
    uint8_t data
);

uint8_t zybo_uart_receive(void);

uint8_t zybo_uart_receive_nonblocking(
    uint8_t *data
);

void zybo_uart_print(
    const char *str
);


#endif