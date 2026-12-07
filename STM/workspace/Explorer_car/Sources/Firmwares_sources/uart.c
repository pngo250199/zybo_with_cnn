#include <stdint.h>

#include "stm32f1xx.h"
#include "uart.h"

#define USART2_PCLK     8000000U
#define UART_BAUDRATE   115200U


/*
 * =====================================================
 * USART2
 *
 * PA2 = TX
 * PA3 = RX
 *
 * Used for PC terminal / CP210x
 * =====================================================
 */

void uart_init(void)
{
    /*
     * Enable GPIOA clock
     */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

    /*
     * Enable USART2 clock
     */
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;


    /*
     * PA2 = USART2_TX
     *
     * Alternate function push-pull
     * Output 50 MHz
     */
    GPIOA->CRL &= ~(0xFU << 8);
    GPIOA->CRL |=  (0xBU << 8);


    /*
     * PA3 = USART2_RX
     *
     * Floating input
     */
    GPIOA->CRL &= ~(0xFU << 12);
    GPIOA->CRL |=  (0x4U << 12);


    /*
     * Baud rate:
     *
     * 8 MHz / 115200
     * BRR = 0x45
     */
    USART2->BRR = 0x45U;


    /*
     * Enable TX
     */
    USART2->CR1 |= USART_CR1_TE;

    /*
     * Enable RX
     */
    USART2->CR1 |= USART_CR1_RE;

    /*
     * Enable USART2
     */
    USART2->CR1 |= USART_CR1_UE;
}


/*
 * Send one character
 */
void uart_transmit(char data)
{
    /*
     * Wait until transmit register is empty
     */
    while (!(USART2->SR & USART_SR_TXE))
    {
    }

    USART2->DR =
        (uint8_t)data;
}


/*
 * Blocking receive
 */
char uart_receive(void)
{
    /*
     * Wait until data arrives
     */
    while (!(USART2->SR & USART_SR_RXNE))
    {
    }

    return (char)(
        USART2->DR & 0xFFU
    );
}


/*
 * Print string
 */
void uart_print(const char *str)
{
    while (*str != '\0')
    {
        uart_transmit(*str);

        str++;
    }
}