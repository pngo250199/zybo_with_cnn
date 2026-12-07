#include <stdint.h>

#include "stm32f1xx.h"
#include "uart.h"
#include "uart1.h""
#include "ultrasound_sensor.h"
#include "ir_sensor.h"
#include "hbridge.h"


/*
 * =====================================================
 * Print unsigned integer to PC debug UART
 * USART2 -> PA2 / PA3
 * =====================================================
 */
static void uart_print_uint(uint32_t value)
{
    char buffer[11];
    int index = 0;

    if (value == 0U)
    {
        uart_transmit('0');
        return;
    }

    while (value > 0U)
    {
        buffer[index] =
            '0' + (value % 10U);

        value /= 10U;
        index++;
    }

    while (index > 0)
    {
        index--;

        uart_transmit(
            buffer[index]
        );
    }
}


/*
 * =====================================================
 * Print unsigned integer to Zybo UART
 * USART1 -> PA9 / PA10
 * =====================================================
 */
static void zybo_uart_print_uint(uint32_t value)
{
    char buffer[11];
    int index = 0;

    if (value == 0U)
    {
        zybo_uart_transmit('0');
        return;
    }

    while (value > 0U)
    {
        buffer[index] =
            '0' + (value % 10U);

        value /= 10U;
        index++;
    }

    while (index > 0)
    {
        index--;

        zybo_uart_transmit(
            (uint8_t)buffer[index]
        );
    }
}


/*
 * =====================================================
 * DWT latency timer
 * =====================================================
 */
static void latency_timer_init(void)
{
    CoreDebug->DEMCR |=
        CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CYCCNT = 0U;

    DWT->CTRL |=
        DWT_CTRL_CYCCNTENA_Msk;
}


int main(void)
{
    uint32_t distance;
    uint32_t ir_obstacle;

    uint32_t start_cycles;
    uint32_t end_cycles;
    uint32_t latency_cycles;
    uint32_t latency_us;

    uint8_t command = 'S';


    /*
     * =================================================
     * Initialize
     * =================================================
     */

    /*
     * USART2
     * PA2 / PA3
     * PC terminal
     */
    uart_init();


    /*
     * USART1
     * PA9 / PA10
     * Zybo communication
     */
    zybo_uart_init();


    ultrasonic_init();

    ir_sensor_init();

    hbridge_init();

    latency_timer_init();


    /*
     * Safe startup state
     */
    HBridge_Stop();


    /*
     * PC debug startup
     */
    uart_print("\r\n");
    uart_print("STM32 + ZYBO ROBOT\r\n");
    uart_print("-----------------\r\n");


    /*
     * Test USART1 transmission
     */
    zybo_uart_transmit('R');
    zybo_uart_transmit('E');
    zybo_uart_transmit('A');
    zybo_uart_transmit('D');
    zybo_uart_transmit('Y');
    zybo_uart_transmit('\n');


    while (1)
    {
        /*
         * =================================================
         * Start STM32 sensor timing
         * =================================================
         */

        start_cycles =
            DWT->CYCCNT;


        /*
         * =================================================
         * Read sensors
         * =================================================
         */

        distance =
            ultrasonic_read_cm();

        ir_obstacle =
            ir_obstacle_detected();


        /*
         * =================================================
         * Send sensor data to Zybo
         *
         * Format:
         *
         * distance,IR\n
         *
         * Example:
         *
         * 25,0
         * 8,1
         * =================================================
         */

        zybo_uart_print_uint(
            distance
        );

        zybo_uart_transmit(',');

        zybo_uart_print_uint(
            ir_obstacle
        );

        zybo_uart_transmit('\n');


        /*
         * =================================================
         * Stop sensor timing
         * =================================================
         */

        end_cycles =
            DWT->CYCCNT;

        latency_cycles =
            end_cycles - start_cycles;

        latency_us =
            latency_cycles /
            (SystemCoreClock / 1000000U);


        /*
         * =================================================
         * Check command from Zybo
         *
         * M = MOVE
         * S = STOP
         *
         * NON-BLOCKING
         * =================================================
         */

        uint8_t received_command;

        if (zybo_uart_receive_nonblocking(
                &received_command))
        {
            if ((received_command == 'M') ||
                (received_command == 'S'))
            {
                command =
                    received_command;
            }
        }


        /*
         * =================================================
         * Motor control
         * =================================================
         */

        if (command == 'M')
        {
            HBridge_Forward();

            HBridge_SetSpeed(50U);
        }
        else
        {
            HBridge_Stop();
        }


        /*
         * =================================================
         * PC debug output
         * =================================================
         */

        uart_print("Distance: ");

        uart_print_uint(distance);

        uart_print(" cm\r\n");


        uart_print("IR Obstacle: ");

        uart_print_uint(ir_obstacle);

        uart_print("\r\n");


        uart_print("Zybo Command: ");

        uart_transmit(
            (char)command
        );

        uart_print("\r\n");


        if (command == 'M')
        {
            uart_print(
                "Motor: FORWARD 50%\r\n"
            );
        }
        else
        {
            uart_print(
                "Motor: STOP\r\n"
            );
        }


        uart_print("Sensor Latency Cycles: ");

        uart_print_uint(
            latency_cycles
        );

        uart_print("\r\n");


        uart_print("Sensor Latency: ");

        uart_print_uint(
            latency_us
        );

        uart_print(" us\r\n");


        uart_print("-----------------\r\n");


        /*
         * =================================================
         * Small delay
         * =================================================
         */

        for (volatile uint32_t i = 0;
             i < 500000U;
             i++)
        {
            __NOP();
        }
    }
}