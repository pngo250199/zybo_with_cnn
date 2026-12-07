#include <stdint.h>

#include "stm32f1xx.h"
#include "uart1.h"


#define UART1_BAUDRATE 115200U


/*
 * =====================================================
 * USART1
 *
 * PA9  = TX
 * PA10 = RX
 *
 * Used for STM32 <-> Zybo communication
 * =====================================================
 */

void zybo_uart_init(void)
{
    uint32_t pclk2;
    uint32_t ppre2;


    /*
     * Enable GPIOA clock
     */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;


    /*
     * Enable USART1 clock
     */
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;


    /*
     * PA9 = USART1_TX
     *
     * Alternate function push-pull
     * Output 50 MHz
     *
     * CRH bits 7:4
     */
    GPIOA->CRH &= ~(0xFU << 4);

    GPIOA->CRH |=
        (0xBU << 4);


    /*
     * PA10 = USART1_RX
     *
     * Floating input
     *
     * CRH bits 11:8
     */
    GPIOA->CRH &= ~(0xFU << 8);

    GPIOA->CRH |=
        (0x4U << 8);


    /*
     * Get current system clock
     */
    SystemCoreClockUpdate();

    pclk2 =
        SystemCoreClock;


    /*
     * Read APB2 prescaler
     *
     * PPRE2 = RCC CFGR bits 13:11
     */
    ppre2 =
        (RCC->CFGR >> 11) & 0x7U;


    /*
     * Calculate actual APB2 clock
     */
    if (ppre2 >= 4U)
    {
        pclk2 >>=
            (ppre2 - 3U);
    }


    /*
     * USART1 baud rate = 115200
     */
    USART1->BRR =
        (pclk2 + (UART1_BAUDRATE / 2U))
        / UART1_BAUDRATE;


    /*
     * Enable TX
     * Enable RX
     * Enable USART1
     */
    USART1->CR1 =
        USART_CR1_TE |
        USART_CR1_RE |
        USART_CR1_UE;
}


/*
 * =====================================================
 * Transmit one byte
 *
 * STM32 PA9 -> Zybo RX
 * =====================================================
 */

void zybo_uart_transmit(uint8_t data)
{
    /*
     * Wait until TX register is empty
     */
    while (!(USART1->SR & USART_SR_TXE))
    {
    }


    /*
     * Send byte
     */
    USART1->DR = data;
}


/*
 * =====================================================
 * Blocking receive
 *
 * STM32 PA10 <- Zybo TX
 * =====================================================
 */

uint8_t zybo_uart_receive(void)
{
    /*
     * Wait until byte received
     */
    while (!(USART1->SR & USART_SR_RXNE))
    {
    }


    return (uint8_t)(
        USART1->DR & 0xFFU
    );
}


/*
 * =====================================================
 * Non-blocking receive
 *
 * Returns:
 *
 * 1 = byte received
 * 0 = no byte available
 * =====================================================
 */

uint8_t zybo_uart_receive_nonblocking(
    uint8_t *data
)
{
    if (USART1->SR & USART_SR_RXNE)
    {
        *data =
            (uint8_t)(
                USART1->DR & 0xFFU
            );

        return 1U;
    }


    return 0U;
}


/*
 * =====================================================
 * Send a string to Zybo
 * =====================================================
 */

void zybo_uart_print(
    const char *str
)
{
    while (*str != '\0')
    {
        zybo_uart_transmit(
            (uint8_t)*str
        );

        str++;
    }
}