#ifndef UART_H
#define UART_H

void uart_init(void);

void uart_transmit(char data);

char uart_receive(void);

void uart_print(const char *str);

#endif