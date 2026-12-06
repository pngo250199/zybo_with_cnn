#include "xparameters.h"
#include "xuartlite.h"
#include "xil_printf.h"
#include "xstatus.h"

#define UART_BASEADDR XPAR_XUARTLITE_0_BASEADDR

int main(void)
{
    XUartLite Uart;
    int Status;

    u8 tx = 'A';
    u8 rx = 0;

    xil_printf("\r\nZybo -> STM32 UART Test\r\n");

    Status = XUartLite_Initialize(&Uart, UART_BASEADDR);

    if (Status != XST_SUCCESS) {
        xil_printf("UART init failed\r\n");
        return XST_FAILURE;
    }

    xil_printf("UART init OK\r\n");

    xil_printf("Sending to STM32: %c\r\n", tx);

    XUartLite_Send(&Uart, &tx, 1);

    while (XUartLite_IsSending(&Uart));

    xil_printf("Waiting for STM32 response...\r\n");

    while (XUartLite_Recv(&Uart, &rx, 1) == 0);

    xil_printf("STM32 returned: %c\r\n", rx);

    if (rx == tx)
        xil_printf("ZYBO <-> STM32 UART PASS\r\n");
    else
        xil_printf("ZYBO <-> STM32 UART FAIL\r\n");

    while (1);

    return 0;
}