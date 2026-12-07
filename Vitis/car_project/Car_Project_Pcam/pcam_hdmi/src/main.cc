#include "xparameters.h"
//#include "xparameters_ps.h" // for INTRs
#include "xil_cache.h"
#include "platform.h"
#include "ov5640/OV5640.h"
#include "ov5640/ScuGicInterruptController.h"
#include "ov5640/PS_GPIO.h"
#include "ov5640/AXI_VDMA.h"
#include "ov5640/PS_IIC.h"

#include "MIPI_D_PHY_RX.h"
#include "MIPI_CSI_2_RX.h"
#include "xuartps.h"

#include <cstdint>
#include <xil_io.h>
#include <xil_types.h>

#include "MIPI_D_PHY_RX.h"
#include "MIPI_CSI_2_RX.h"
#include "xuartps.h"
#include "xuartlite.h"

#include "xgpio.h"
#include "xtmrctr.h"
#include "xstatus.h"

#include <arm_neon.h>
#include "cnn.h"
#include "test_image.h"

#include "xil_cache.h"
#include "sleep.h"

#define IRPT_CTL_DEVID 		XPAR_XSCUGIC_0_BASEADDR
#define GPIO_DEVID			XPAR_GPIO0_BASEADDR
#define GPIO_IRPT_ID		XPAR_PS7_GPIO_0_INTR
#define CAM_I2C_DEVID		XPAR_I2C0_BASEADDR
#define CAM_I2C_IRPT_ID		XPAR_PS7_I2C_0_INTR
#define VDMA_DEVID			XPAR_AXI_VDMA_0_BASEADDR
#define VDMA_MM2S_IRPT_ID	XPAR_FABRIC_AXI_VDMA_0_INTR
#define VDMA_S2MM_IRPT_ID	XPAR_FABRIC_AXI_VDMA_0_INTR_1
#define CAM_I2C_SCLK_RATE	100000

#define DDR_BASE_ADDR		XPAR_DDR_MEM_BASEADDR
#define MEM_BASE_ADDR		(DDR_BASE_ADDR + 0x0A000000)

#define GAMMA_BASE_ADDR     XPAR_AXI_GAMMACORRECTION_0_BASEADDR

#define DEBUG_EN            0x0
#define UART_BASEADDR       XPS_UART0_BASEADDR

#define DEBUG_EN              0x0

#define STM32_UART_BASEADDR   XPAR_XUARTLITE_0_BASEADDR

#define SENSOR_MOTOR_GPIO_BASEADDR  XPAR_AXI_GPIO_0_BASEADDR
#define MOTOR_PWM_BASEADDR          XPAR_AXI_TIMER_0_BASEADDR
#define CNN_LED_GPIO_BASEADDR       XPAR_AXI_GPIO_1_BASEADDR

#define SENSOR_CHANNEL  1
#define MOTOR_CHANNEL   2

#define PERF_BASE XPAR_MYIP_0_BASEADDR

#define PERF_CONTROL (PERF_BASE + 0x00)
#define PERF_COUNT   (PERF_BASE + 0x04)


using namespace digilent;

void dFlushUart();
uint8_t dGetChar();
void pipeline_mode_change(AXI_VDMA<ScuGicInterruptController>& vdma_driver,
                          OV5640& cam,
                          VideoOutput& vid,
                          Resolution res,
                          OV5640_cfg::mode_t mode
                          );

int main()
{
	//init_platform();
    //Xil_ICacheEnable();
    //Xil_DCacheEnable();
	
	XUartLite stm32_uart;
	XGpio sensor_motor_gpio;
	XTmrCtr motor_pwm;
    XGpio cnn_led_gpio;
    
static unsigned char camera_64x64[64 * 64 * 3];

int led_status = XGpio_Initialize(
    &cnn_led_gpio,
    CNN_LED_GPIO_BASEADDR
);

if (led_status != XST_SUCCESS)
{
    xil_printf("CNN LED GPIO initialization FAILED\r\n");
}
else
{
    xil_printf("CNN LED GPIO initialization OK\r\n");
}

XGpio_SetDataDirection(
    &cnn_led_gpio,
    1,
    0x0
);

XGpio_DiscreteWrite(
    &cnn_led_gpio,
    1,
    0x0
);
    
	


// ========================================
// Sensor + H-Bridge GPIO initialization
// ========================================

int gpio_status = XGpio_Initialize(
    &sensor_motor_gpio,
    SENSOR_MOTOR_GPIO_BASEADDR
);

if (gpio_status != XST_SUCCESS)
{
    xil_printf("Sensor/Motor GPIO initialization FAILED\r\n");
}
else
{
    xil_printf("Sensor/Motor GPIO initialization OK\r\n");
}

// Channel 1: two sensor inputs
XGpio_SetDataDirection(
    &sensor_motor_gpio,
    SENSOR_CHANNEL,
    0x3
);

// Channel 2: H-bridge IN1 and IN2 outputs
XGpio_SetDataDirection(
    &sensor_motor_gpio,
    MOTOR_CHANNEL,
    0x0
);

// Safe state: motor OFF
XGpio_DiscreteWrite(
    &sensor_motor_gpio,
    MOTOR_CHANNEL,
    0x0
);


// ========================================
// Motor PWM initialization
// ========================================

int pwm_status = XTmrCtr_Initialize(
    &motor_pwm,
    MOTOR_PWM_BASEADDR
);

if (pwm_status != XST_SUCCESS)
{
    xil_printf("Motor PWM initialization FAILED\r\n");
}
else
{
    xil_printf("Motor PWM initialization OK\r\n");
}

// 20 kHz PWM
// Period    = 50,000 ns
// High time = 25,000 ns
// Duty      = 50%
XTmrCtr_PwmConfigure(
    &motor_pwm,
    50000,
    25000
);

// Keep motor disabled initially
XTmrCtr_PwmDisable(&motor_pwm);

	
	ScuGicInterruptController irpt_ctl(
        IRPT_CTL_DEVID
    );
	PS_GPIO<ScuGicInterruptController> gpio_driver(
        GPIO_DEVID,
        irpt_ctl,
        GPIO_IRPT_ID
    );
	PS_IIC<ScuGicInterruptController> iic_driver(
        CAM_I2C_DEVID,
        irpt_ctl,
        CAM_I2C_IRPT_ID,
        CAM_I2C_SCLK_RATE
    );
	OV5640 cam(
        iic_driver,
        gpio_driver
    );
	AXI_VDMA<ScuGicInterruptController> vdma_driver(
        VDMA_DEVID,
        MEM_BASE_ADDR,
        irpt_ctl,
        VDMA_MM2S_IRPT_ID,
        VDMA_S2MM_IRPT_ID
    );
	VideoOutput vid(
        XPAR_VTG_BASEADDR,
        XPAR_VIDEO_DYNCLK_BASEADDR
    );
	pipeline_mode_change(
        vdma_driver,
        cam,
        vid,
        Resolution::R1920_1080_60_PP,
        OV5640_cfg::mode_t::MODE_1080P_1920_1080_30fps
    );
	xil_printf("Video init done.\r\n");

	//uart function
	//XUartLite stm32_uart;

int uart_status = XUartLite_Initialize(
    &stm32_uart,
    STM32_UART_BASEADDR
);

if (uart_status != XST_SUCCESS)
{
    xil_printf("STM32 UART initialization FAILED\r\n");
}
else
{
    xil_printf("STM32 UART initialization OK\r\n");
}


	// Liquid lens control
	uint8_t read_char0 = 0;
	uint8_t read_char1 = 0;
	uint8_t read_char2 = 0;
	uint8_t read_char4 = 0;
	uint8_t read_char5 = 0;
	uint16_t reg_addr;
	uint8_t reg_value;

	while (1)
    {
		xil_printf("\r\n\r\n\r\nPcam 5C MAIN OPTIONS\r\n");
		xil_printf("\r\nPlease press the key corresponding to the desired option:");
		xil_printf("\r\n  a. Change Resolution");
		xil_printf("\r\n  b. Change Liquid Lens Focus");
		xil_printf("\r\n  d. Change Image Format (Raw or RGB)");
		xil_printf("\r\n  e. Write a Register Inside the Image Sensor");
		xil_printf("\r\n  f. Read a Register Inside the Image Sensor");
		xil_printf("\r\n  g. Change Gamma Correction Factor Value");
		xil_printf("\r\n  h. Change AWB Settings\r\n\r\n");
		xil_printf("\r\n  i. Test STM32 UART\r\n\r\n");
		xil_printf("\r\n  j. Test Sensors / H-Bridge\r\n");
		xil_printf("\r\n  k. Test Camera Processing Latency\r\n");
		xil_printf("\r\n  l. Final test \r\n");
        xil_printf("\r\n  m. Read live camera pixel\r\n");
        xil_printf("\r\n  n. Test CNN + LED\r\n");
        xil_printf("\r\n  o. Test NEON CNN\r\n");
		read_char0 = getchar(); getchar();
		xil_printf("Read: %d\r\n", read_char0);

		switch (read_char0) 
        {
		case 'a':
			xil_printf("\r\n  Please press the key corresponding to the desired resolution:");
			xil_printf("\r\n    1. 1280 x 720, 60fps");
			xil_printf("\r\n    2. 1920 x 1080, 15fps");
			xil_printf("\r\n    3. 1920 x 1080, 30fps");

			read_char1 = getchar(); getchar();
			xil_printf("\r\nRead: %d", read_char1);

			switch (read_char1) 
            {
			case '1':
				pipeline_mode_change(
                    vdma_driver,
                    cam,
                    vid,
                    Resolution::R1280_720_60_PP,
                    OV5640_cfg::mode_t::MODE_720P_1280_720_60fps
                );
				xil_printf("Resolution change done.\r\n");
				break;
			case '2':
				pipeline_mode_change(
                    vdma_driver,
                    cam,
                    vid,
                    Resolution::R1920_1080_60_PP,
                    OV5640_cfg::mode_t::MODE_1080P_1920_1080_15fps
                );
				xil_printf("Resolution change done.\r\n");
				break;
			case '3':
				pipeline_mode_change(
                    vdma_driver,
                    cam,
                    vid,
                    Resolution::R1920_1080_60_PP,
                    OV5640_cfg::mode_t::MODE_1080P_1920_1080_30fps
                );
				xil_printf("Resolution change done.\r\n");
				break;
			default:
				xil_printf("\r\n  Selection is outside the available options! Please retry...");
			}
			break;

		case 'b':
			xil_printf("\r\n\r\nPlease enter value of liquid lens register, in hex, with small letters (2 nibbles): 0x");
			//A, B, C,..., F need to be entered with small letters
			while (read_char1 < 48) {
				read_char1 = getchar();
			}
			while (read_char2 < 48) {
				read_char2 = getchar(); getchar();
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char1 <= 57) {
				read_char1 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char1 -= 87;
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char2 <= 57) {
				read_char2 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char2 -= 87;
			}
			cam.writeRegLiquid((uint8_t) (16*read_char1 + read_char2));
			xil_printf("\r\nWrote to liquid lens controller: %x", (uint8_t) (16*read_char1 + read_char2));
			break;

		case 'd':
			xil_printf("\r\n  Please press the key corresponding to the desired setting:");
			xil_printf("\r\n    1. Select image format to be RGB, output still Raw");
			xil_printf("\r\n    2. Select image format & output to both be Raw");
			
            read_char1 = getchar(); getchar();
			xil_printf("\r\nRead: %d", read_char1);
			
            switch (read_char1) 
            {
			case '1':
				cam.set_isp_format(OV5640_cfg::isp_format_t::ISP_RGB);
				xil_printf("Settings change done.\r\n");
				break;
			case '2':
				cam.set_isp_format(OV5640_cfg::isp_format_t::ISP_RAW);
				xil_printf("Settings change done.\r\n");
				break;
			default:
				xil_printf("\r\n  Selection is outside the available options! Please retry...");
			}
			break;

		case 'e':
			xil_printf("\r\nPlease enter address of image sensor register, in hex, with small letters (4 nibbles): \r\n");
			//A, B, C,..., F need to be entered with small letters
			while (read_char1 < 48) {
				read_char1 = getchar();
			}
			while (read_char2 < 48) {
				read_char2 = getchar();
			}
			while (read_char4 < 48) {
				read_char4 = getchar();
			}
			while (read_char5 < 48) {
				read_char5 = getchar(); getchar();
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char1 <= 57) {
				read_char1 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char1 -= 87;
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char2 <= 57) {
				read_char2 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char2 -= 87;
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char4 <= 57) {
				read_char4 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char4 -= 87;
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char5 <= 57) {
				read_char5 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char5 -= 87;
			}
			reg_addr = 16*(16*(16*read_char1 + read_char2)+read_char4)+read_char5;
			xil_printf("Desired Register Address: %x\r\n", reg_addr);

			read_char1 = 0;
			read_char2 = 0;
			xil_printf("\r\nPlease enter value of image sensor register, in hex, with small letters (2 nibbles): \r\n");
			//A, B, C,..., F need to be entered with small letters
			while (read_char1 < 48) {
				read_char1 = getchar();
			}
			while (read_char2 < 48) {
				read_char2 = getchar(); getchar();
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char1 <= 57) {
				read_char1 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char1 -= 87;
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char2 <= 57) {
				read_char2 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char2 -= 87;
			}
			reg_value = 16*read_char1 + read_char2;
			xil_printf("Desired Register Value: %x\r\n", reg_value);
			cam.writeReg(reg_addr, reg_value);
			xil_printf("Register write done.\r\n");

			break;

		case 'f':
			xil_printf("Please enter address of image sensor register, in hex, with small letters (4 nibbles): \r\n");
			//A, B, C,..., F need to be entered with small letters
			while (read_char1 < 48) {
				read_char1 = getchar();
			}
			while (read_char2 < 48) {
				read_char2 = getchar();
			}
			while (read_char4 < 48) {
				read_char4 = getchar();
			}
			while (read_char5 < 48) {
				read_char5 = getchar(); getchar();
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char1 <= 57) {
				read_char1 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char1 -= 87;
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char2 <= 57) {
				read_char2 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char2 -= 87;
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char4 <= 57) {
				read_char4 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char4 -= 87;
			}
			// If character is a digit, convert from ASCII code to a digit between 0 and 9
			if (read_char5 <= 57) {
				read_char5 -= 48;
			}
			// If character is a letter, convert ASCII code to a number between 10 and 15
			else {
				read_char5 -= 87;
			}
			reg_addr = 16*(16*(16*read_char1 + read_char2)+read_char4)+read_char5;
			xil_printf("Desired Register Address: %x\r\n", reg_addr);

			cam.readReg(reg_addr, reg_value);
			xil_printf("Value of Desired Register: %x\r\n", reg_value);
			break;

		case 'g':
			xil_printf("  Please press the key corresponding to the desired Gamma factor:\r\n");
			xil_printf("    1. Gamma Factor = 1\r\n");
			xil_printf("    2. Gamma Factor = 1/1.2\r\n");
			xil_printf("    3. Gamma Factor = 1/1.5\r\n");
			xil_printf("    4. Gamma Factor = 1/1.8\r\n");
			xil_printf("    5. Gamma Factor = 1/2.2\r\n");
			
            read_char1 = getchar(); getchar();

			xil_printf("Read: %d\r\n", read_char1);
            // Convert from ASCII to numeric
			read_char1 = read_char1 - 48;
			if ((read_char1 > 0) && (read_char1 < 6)) {
				Xil_Out32(GAMMA_BASE_ADDR, read_char1-1);
				xil_printf("Gamma value changed to option %d.\r\n", read_char1);
			}
			else {
				xil_printf("  Selection is outside the available options! Please retry...\r\n");
			}
			break;

		case 'h':
			xil_printf("  Please press the key corresponding to the desired AWB change:\r\n");
			xil_printf("    1. Enable Advanced AWB\r\n");
			xil_printf("    2. Enable Simple AWB\r\n");
			xil_printf("    3. Disable AWB\r\n");
			
            read_char1 = getchar(); getchar();
			
            xil_printf("Read: %d\r\n", read_char1);
			
            switch (read_char1)
            {
			case '1':
				cam.set_awb(OV5640_cfg::awb_t::AWB_ADVANCED);
				xil_printf("Enabled Advanced AWB\r\n");
				break;
			case '2':
				cam.set_awb(OV5640_cfg::awb_t::AWB_SIMPLE);
				xil_printf("Enabled Simple AWB\r\n");
				break;
			case '3':
				cam.set_awb(OV5640_cfg::awb_t::AWB_DISABLED);
				xil_printf("Disabled AWB\r\n");
				break;
			default:
				xil_printf("  Selection is outside the available options! Please retry...\r\n");
			}
			break;

	case 'i':
{
    xil_printf(
        "\r\nSTM32 UART RECEIVE TEST\r\n"
    );

    xil_printf(
        "Waiting for STM32 data...\r\n"
    );

    char buffer[32];
    int index = 0;

    while (1)
    {
        u8 rx;

        if (XUartLite_Recv(
                &stm32_uart,
                &rx,
                1
            ) > 0)
        {
            if (rx == '\n')
            {
                buffer[index] = '\0';
                break;
            }

            if (rx != '\r' &&
                index < 31)
            {
                buffer[index] =
                    (char)rx;

                index++;
            }
        }
    }

    xil_printf(
        "STM32 Data: %s\r\n",
        buffer
    );

    break;
}
    

	case 'j':
{
    // Reset timer
    Xil_Out32(PERF_CONTROL, 0x2);
    Xil_Out32(PERF_CONTROL, 0x0);

    // Start timer
    Xil_Out32(PERF_CONTROL, 0x1);

    // Read IR
    u32 sensors = XGpio_DiscreteRead(
        &sensor_motor_gpio,
        SENSOR_CHANNEL
    );

    u32 ir = sensors & 0x1;

    int decision;

    // IR active-low
    if (ir == 0)
    {
        decision = 0;   // STOP

        XTmrCtr_PwmDisable(&motor_pwm);

        XGpio_DiscreteWrite(
            &sensor_motor_gpio,
            MOTOR_CHANNEL,
            0x0
        );
    }
    else
    {
        decision = 1;   // MOVE

        XGpio_DiscreteWrite(
            &sensor_motor_gpio,
            MOTOR_CHANNEL,
            0x1
        );

        XTmrCtr_PwmEnable(&motor_pwm);
    }

    // Stop timer
    Xil_Out32(PERF_CONTROL, 0x0);

    u32 cycles = Xil_In32(PERF_COUNT);
    u32 latency_ns = cycles * 20;

    xil_printf(
        "IR=%d, Decision=%d, Latency=%d ns\r\n",
        (int)ir,
        decision,
        (int)latency_ns
    );

    break;
}

case 'k':
{
    const u32 WIDTH  = 1920;
    const u32 HEIGHT = 1080;
    const u32 FRAME_SIZE = WIDTH * HEIGHT * 3;

    volatile u8 *frame0 =
        (volatile u8 *)MEM_BASE_ADDR;

    volatile u8 *frame1 =
        (volatile u8 *)(MEM_BASE_ADDR + FRAME_SIZE);

    volatile u8 *frame2 =
        (volatile u8 *)(MEM_BASE_ADDR + (2 * FRAME_SIZE));

    // Make sure CPU does not use old cached camera data
    Xil_DCacheInvalidateRange(
        (INTPTR)frame0,
        FRAME_SIZE * 3
    );

    u32 checksum0 = 0;
    u32 checksum1 = 0;
    u32 checksum2 = 0;

    for (u32 i = 0; i < WIDTH * HEIGHT; i++)
    {
        checksum0 += frame0[i * 3];
        checksum1 += frame1[i * 3];
        checksum2 += frame2[i * 3];
    }

    xil_printf(
        "\r\nFrame0 checksum = %d\r\n",
        (int)checksum0
    );

    xil_printf(
        "Frame1 checksum = %d\r\n",
        (int)checksum1
    );

    xil_printf(
        "Frame2 checksum = %d\r\n",
        (int)checksum2
    );

    break;
}
case 'l':
{
    // =====================================
    // 1. Receive STM32 sensor data
    // Format: distance,ir\n
    // Example: 25,0
    // =====================================

    char sensor_buffer[32];
    int buffer_index = 0;

    xil_printf("\r\nWaiting for STM32 sensor data...\r\n");

    while (1)
    {
        u8 rx;

        if (XUartLite_Recv(
                &stm32_uart,
                &rx,
                1
            ) > 0)
        {
            if (rx == '\n')
            {
                sensor_buffer[buffer_index] = '\0';
                break;
            }

            if (buffer_index < 31)
            {
                sensor_buffer[buffer_index] = (char)rx;
                buffer_index++;
            }
        }
    }


    // =====================================
    // 2. Parse distance and IR
    // =====================================

    int distance = 0;
    int ir = 0;

    int i = 0;

    // Read distance
    while ((sensor_buffer[i] >= '0') &&
           (sensor_buffer[i] <= '9'))
    {
        distance =
            distance * 10 +
            (sensor_buffer[i] - '0');

        i++;
    }

    // Skip comma
    if (sensor_buffer[i] == ',')
    {
        i++;
    }

    // Read IR value
    while ((sensor_buffer[i] >= '0') &&
           (sensor_buffer[i] <= '9'))
    {
        ir =
            ir * 10 +
            (sensor_buffer[i] - '0');

        i++;
    }


    xil_printf(
        "STM32 Distance = %d cm\r\n",
        distance
    );

    xil_printf(
        "STM32 IR = %d\r\n",
        ir
    );


    // =====================================
    // 3. Prepare live camera image
    // =====================================

    const int WIDTH  = 1920;
    const int HEIGHT = 1080;

    const int CROP_SIZE = 640;

    const int X_OFFSET =
        (WIDTH - CROP_SIZE) / 2;

    const int Y_OFFSET =
        (HEIGHT - CROP_SIZE) / 2;

    volatile u8 *frame =
        (volatile u8 *)MEM_BASE_ADDR;

    Xil_DCacheInvalidateRange(
        (INTPTR)frame,
        WIDTH * HEIGHT * 3
    );

    for (int y = 0; y < 64; y++)
    {
        for (int x = 0; x < 64; x++)
        {
            int src_x =
                X_OFFSET +
                (x * CROP_SIZE) / 64;

            int src_y =
                Y_OFFSET +
                (y * CROP_SIZE) / 64;

            int src_index =
                (src_y * WIDTH + src_x) * 3;

            int dst_index =
                (y * 64 + x) * 3;

            unsigned char gray =
                (frame[src_index + 0] +
                 frame[src_index + 2]) / 2;

            camera_64x64[dst_index + 0] = gray;
            camera_64x64[dst_index + 1] = gray;
            camera_64x64[dst_index + 2] = gray;
        }
    }


    // =====================================
    // 4. Start Zybo processing timer
    // =====================================

    Xil_Out32(PERF_CONTROL, 0x2);
    Xil_Out32(PERF_CONTROL, 0x0);

    Xil_Out32(PERF_CONTROL, 0x1);


    // =====================================
    // 5. Run CNN
    // =====================================

    float prediction =
        cnn_predict(camera_64x64);


    // =====================================
    // 6. Combine all sensor information
    // =====================================

    bool cnn_obstacle =
        (prediction >= 0.3f);

    bool ir_obstacle =
        (ir != 0);

    bool ultrasonic_obstacle =
        ((distance > 0) &&
         (distance < 20));

    bool obstacle =
        cnn_obstacle ||
        ir_obstacle ||
        ultrasonic_obstacle;


    // =====================================
    // 7. Send final command to STM32
    // =====================================

    u8 command;

    if (obstacle)
    {
        command = 'S';
    }
    else
    {
        command = 'M';
    }

    XUartLite_Send(
        &stm32_uart,
        &command,
        1
    );

    while (XUartLite_IsSending(
        &stm32_uart
    ))
    {
    }


    // =====================================
    // 8. Stop timer
    // =====================================

    Xil_Out32(PERF_CONTROL, 0x0);

    u32 cycles =
        Xil_In32(PERF_COUNT);

    u32 latency_us =
        cycles / 50;

    u32 latency_ms =
        latency_us / 1000;


    // =====================================
    // 9. Print results
    // =====================================

    int prediction_scaled =
        (int)(prediction * 1000.0f);

    xil_printf(
        "CNN Prediction = %d.%03d\r\n",
        prediction_scaled / 1000,
        prediction_scaled % 1000
    );

    xil_printf(
        "CNN Obstacle = %d\r\n",
        (int)cnn_obstacle
    );

    xil_printf(
        "IR Obstacle = %d\r\n",
        (int)ir_obstacle
    );

    xil_printf(
        "Ultrasonic Obstacle = %d\r\n",
        (int)ultrasonic_obstacle
    );

    xil_printf(
        "Command sent to STM32 = %c\r\n",
        command
    );

    xil_printf(
        "Zybo processing cycles = %d\r\n",
        (int)cycles
    );

    xil_printf(
        "Zybo processing latency = %d us\r\n",
        (int)latency_us
    );

    xil_printf(
        "Zybo processing latency = %d ms\r\n",
        (int)latency_ms
    );


    // =====================================
    // 10. LED indication
    // =====================================

    if (obstacle)
    {
        XGpio_DiscreteWrite(
            &cnn_led_gpio,
            1,
            0x1
        );

        xil_printf(
            "FINAL RESULT: OBSTACLE -> STM32 STOP\r\n"
        );
    }
    else
    {
        XGpio_DiscreteWrite(
            &cnn_led_gpio,
            1,
            0x0
        );

        xil_printf(
            "FINAL RESULT: CLEAR -> STM32 MOVE\r\n"
        );
    }

    break;
}
case 'm':
{
    const u32 WIDTH  = 1920;
    const u32 HEIGHT = 1080;

    volatile u8 *frame =
        (volatile u8 *)MEM_BASE_ADDR;

    // Read pixel near center of image
    const u32 x = WIDTH / 2;
    const u32 y = HEIGHT / 2;

    const u32 pixel_index =
        (y * WIDTH + x) * 3;

    xil_printf("\r\nReading center camera pixel...\r\n");

    for (int i = 0; i < 10; i++)
    {
        Xil_DCacheInvalidateRange(
            (INTPTR)&frame[pixel_index],
            32
        );

        u8 r = frame[pixel_index + 0];
        u8 g = frame[pixel_index + 1];
        u8 b = frame[pixel_index + 2];

        xil_printf(
            "%d: R=%d G=%d B=%d\r\n",
            i,
            (int)r,
            (int)g,
            (int)b
        );

        usleep(200000);
    }

    break;
}

case 'n':
{
    const int WIDTH  = 1920;
    const int HEIGHT = 1080;

    // =====================================
    // Camera crop settings
    // =====================================
    const int CROP_SIZE = 640;

    const int X_OFFSET =
        (WIDTH - CROP_SIZE) / 2;     // 640

    const int Y_OFFSET =
        (HEIGHT - CROP_SIZE) / 2;    // 220

    volatile u8 *frame =
        (volatile u8 *)MEM_BASE_ADDR;

    // Refresh camera frame from DDR
    Xil_DCacheInvalidateRange(
        (INTPTR)frame,
        WIDTH * HEIGHT * 3
    );

    // =====================================
    // Camera 640x640 crop -> 64x64 CNN image
    // =====================================
    for (int y = 0; y < 64; y++)
    {
        for (int x = 0; x < 64; x++)
        {
            int src_x =
                X_OFFSET + (x * CROP_SIZE) / 64;

            int src_y =
                Y_OFFSET + (y * CROP_SIZE) / 64;

            int src_index =
                (src_y * WIDTH + src_x) * 3;

            int dst_index =
                (y * 64 + x) * 3;

            // Use two valid camera bytes
            unsigned char gray =
                (frame[src_index + 0] +
                 frame[src_index + 2]) / 2;

            camera_64x64[dst_index + 0] = gray;
            camera_64x64[dst_index + 1] = gray;
            camera_64x64[dst_index + 2] = gray;
        }
    }

    // =====================================
    // CNN latency timer
    // =====================================

    // Reset timer
    Xil_Out32(PERF_CONTROL, 0x2);
    Xil_Out32(PERF_CONTROL, 0x0);

    // Start timer
    Xil_Out32(PERF_CONTROL, 0x1);

    // Run CNN
    float prediction =
        cnn_predict(camera_64x64);

    // Stop timer
    Xil_Out32(PERF_CONTROL, 0x0);

    // Read timer
    u32 cnn_cycles =
        Xil_In32(PERF_COUNT);

    // 50 MHz timer
    u32 cnn_latency_us =
        cnn_cycles / 50;

    u32 cnn_latency_ms =
        cnn_latency_us / 1000;

    // =====================================
    // CNN prediction
    // =====================================

    int prediction_scaled =
        (int)(prediction * 1000.0f);

    xil_printf(
        "\r\nPrediction = %d.%03d\r\n",
        prediction_scaled / 1000,
        prediction_scaled % 1000
    );

    xil_printf(
        "CNN cycles = %d\r\n",
        (int)cnn_cycles
    );

    xil_printf(
        "CNN latency = %d us\r\n",
        (int)cnn_latency_us
    );

    xil_printf(
        "CNN latency = %d ms\r\n",
        (int)cnn_latency_ms
    );

    // =====================================
    // Read IR sensor
    // =====================================

    u32 sensors =
        XGpio_DiscreteRead(
            &sensor_motor_gpio,
            SENSOR_CHANNEL
        );

    u32 ir =
        sensors & 0x1;

    // IR is active-low
    bool ir_obstacle =
        (ir == 0);

    // CNN threshold
    bool cnn_obstacle =
        (prediction >= 0.3f);

    // =====================================
    // Final sensor fusion
    //
    // IR obstacle OR CNN obstacle = STOP
    // =====================================

    bool obstacle =
        ir_obstacle || cnn_obstacle;

    xil_printf(
        "IR obstacle = %d\r\n",
        (int)ir_obstacle
    );

    xil_printf(
        "CNN obstacle = %d\r\n",
        (int)cnn_obstacle
    );

    // =====================================
    // Final decision
    // =====================================

    if (obstacle)
    {
        xil_printf("FINAL RESULT: OBSTACLE -> STOP\r\n");

        // LED ON
        XGpio_DiscreteWrite(
            &cnn_led_gpio,
            1,
            0x1
        );

        // Stop PWM
        XTmrCtr_PwmDisable(
            &motor_pwm
        );

        // H-Bridge OFF
        XGpio_DiscreteWrite(
            &sensor_motor_gpio,
            MOTOR_CHANNEL,
            0x0
        );
    }
    else
    {
        xil_printf("FINAL RESULT: CLEAR -> MOVE\r\n");

        // LED OFF
        XGpio_DiscreteWrite(
            &cnn_led_gpio,
            1,
            0x0
        );

        // Motor forward
        XGpio_DiscreteWrite(
            &sensor_motor_gpio,
            MOTOR_CHANNEL,
            0x1
        );

        // Enable PWM
        XTmrCtr_PwmEnable(
            &motor_pwm
        );
    }

    break;
}
case 'o':
{
    const int WIDTH  = 1920;
    const int HEIGHT = 1080;

    // =====================================
    // Camera crop settings
    // =====================================
    const int CROP_SIZE = 640;

    const int X_OFFSET =
        (WIDTH - CROP_SIZE) / 2;     // 640

    const int Y_OFFSET =
        (HEIGHT - CROP_SIZE) / 2;    // 220

    volatile u8 *frame =
        (volatile u8 *)MEM_BASE_ADDR;

    // Refresh camera frame from DDR
    Xil_DCacheInvalidateRange(
        (INTPTR)frame,
        WIDTH * HEIGHT * 3
    );

    // =====================================
    // Camera 640x640 crop -> 64x64
    // =====================================
    for (int y = 0; y < 64; y++)
    {
        for (int x = 0; x < 64; x++)
        {
            int src_x =
                X_OFFSET + (x * CROP_SIZE) / 64;

            int src_y =
                Y_OFFSET + (y * CROP_SIZE) / 64;

            int src_index =
                (src_y * WIDTH + src_x) * 3;

            int dst_index =
                (y * 64 + x) * 3;

            unsigned char gray =
                (frame[src_index + 0] +
                 frame[src_index + 2]) / 2;

            camera_64x64[dst_index + 0] = gray;
            camera_64x64[dst_index + 1] = gray;
            camera_64x64[dst_index + 2] = gray;
        }
    }

    // =====================================
    // NEON CNN latency timer
    // =====================================

    // Reset timer
    Xil_Out32(PERF_CONTROL, 0x2);
    Xil_Out32(PERF_CONTROL, 0x0);

    // Start timer
    Xil_Out32(PERF_CONTROL, 0x1);

    // Run NEON CNN
    float prediction =
        cnn_predict_neon(camera_64x64);

    // Stop timer
    Xil_Out32(PERF_CONTROL, 0x0);

    // Read timer
    u32 cnn_cycles =
        Xil_In32(PERF_COUNT);

    // 50 MHz timer
    u32 cnn_latency_us =
        cnn_cycles / 50;

    u32 cnn_latency_ms =
        cnn_latency_us / 1000;

    // =====================================
    // Print NEON CNN results
    // =====================================

    int prediction_scaled =
        (int)(prediction * 1000.0f);

    xil_printf(
        "\r\nNEON Prediction = %d.%03d\r\n",
        prediction_scaled / 1000,
        prediction_scaled % 1000
    );

    xil_printf(
        "NEON CNN cycles = %d\r\n",
        (int)cnn_cycles
    );

    xil_printf(
        "NEON CNN latency = %d us\r\n",
        (int)cnn_latency_us
    );

    xil_printf(
        "NEON CNN latency = %d ms\r\n",
        (int)cnn_latency_ms
    );

    // =====================================
    // Read IR sensor
    // =====================================

    u32 sensors =
        XGpio_DiscreteRead(
            &sensor_motor_gpio,
            SENSOR_CHANNEL
        );

    u32 ir =
        sensors & 0x1;

    // IR active-low
    bool ir_obstacle =
        (ir == 0);

    // Same threshold as normal CNN
    bool cnn_obstacle =
        (prediction >= 0.3f);

    // =====================================
    // Sensor fusion
    // =====================================

    bool obstacle =
        ir_obstacle || cnn_obstacle;

    xil_printf(
        "IR obstacle = %d\r\n",
        (int)ir_obstacle
    );

    xil_printf(
        "NEON CNN obstacle = %d\r\n",
        (int)cnn_obstacle
    );

    // =====================================
    // Final decision
    // =====================================

    if (obstacle)
    {
        xil_printf(
            "FINAL RESULT: OBSTACLE -> STOP\r\n"
        );

        // LED ON
        XGpio_DiscreteWrite(
            &cnn_led_gpio,
            1,
            0x1
        );

        // Stop motor
        XTmrCtr_PwmDisable(
            &motor_pwm
        );

        XGpio_DiscreteWrite(
            &sensor_motor_gpio,
            MOTOR_CHANNEL,
            0x0
        );
    }
    else
    {
        xil_printf(
            "FINAL RESULT: CLEAR -> MOVE\r\n"
        );

        // LED OFF
        XGpio_DiscreteWrite(
            &cnn_led_gpio,
            1,
            0x0
        );

        // Motor forward
        XGpio_DiscreteWrite(
            &sensor_motor_gpio,
            MOTOR_CHANNEL,
            0x1
        );

        XTmrCtr_PwmEnable(
            &motor_pwm
        );
    }

    break;
}
default:
			xil_printf("  Selection is outside the available options! Please retry...\r\n");
		}

		read_char1 = 0;
		read_char2 = 0;
		read_char4 = 0;
		read_char5 = 0;
	}

	//cleanup_platform();
    //Xil_ICacheDisable();
    //Xil_DCacheDisable();
    
	return 0;
}

void dFlushUart()
{
    while (XUartPs_IsReceiveData(UART_BASEADDR))
		XUartPs_ReadReg(UART_BASEADDR, XUARTPS_FIFO_OFFSET);
}

uint8_t dGetChar()
{
    uint8_t chRxCh = '0';
    //dFlushUart();
    /* Wait for data on UART */
    while (XUartPs_IsReceiveData(UART_BASEADDR))
    {
        chRxCh = XUartPs_ReadReg(UART_BASEADDR, XUARTPS_FIFO_OFFSET);
        if (chRxCh == '\n')
        {
            break;
        }
    }
    return chRxCh;
}

void pipeline_mode_change(AXI_VDMA<ScuGicInterruptController>& vdma_driver,
                          OV5640& cam,
                          VideoOutput& vid,
                          Resolution res,
                          OV5640_cfg::mode_t mode
                          )
{
	// Bring up input pipeline back-to-front
    vdma_driver.resetWrite();
    MIPI_CSI_2_RX_mWriteReg(
        XPAR_MIPI_CSI_2_RX_0_BASEADDR, 
        CR_OFFSET, 
        (CR_RESET_MASK & ~CR_ENABLE_MASK)
    );
    MIPI_D_PHY_RX_mWriteReg(
        XPAR_MIPI_D_PHY_RX_0_BASEADDR, 
        CR_OFFSET, 
        (CR_RESET_MASK & ~CR_ENABLE_MASK)
    );
#if (DEBUG_EN == 0x0)
    cam.reset();
#endif
    vdma_driver.configureWrite(
        timing[static_cast<int>(res)].h_active,
        timing[static_cast<int>(res)].v_active
    );
    // Set Gamma correction factor to 1/1.8
    Xil_Out32(GAMMA_BASE_ADDR, 3);
    // TODO CSI-2, D-PHY config here
#if (DEBUG_EN == 0x0)
    cam.init();
    vdma_driver.enableWrite();
#endif
    MIPI_CSI_2_RX_mWriteReg(
        XPAR_MIPI_CSI_2_RX_0_BASEADDR,
        CR_OFFSET,
        CR_ENABLE_MASK
    );
    MIPI_D_PHY_RX_mWriteReg(
        XPAR_MIPI_D_PHY_RX_0_BASEADDR,
        CR_OFFSET,
        CR_ENABLE_MASK
    );
#if (DEBUG_EN == 0x0)
    cam.set_mode(mode);
    cam.set_awb(OV5640_cfg::awb_t::AWB_ADVANCED);
#endif
    // Bring up output pipeline back-to-front
    vid.reset();
    vdma_driver.resetRead();
    vid.configure(res);
    // Alloc mem for frames
    vdma_driver.configureRead(
        timing[static_cast<int>(res)].h_active,
        timing[static_cast<int>(res)].v_active
    );
#if (DEBUG_EN == 0x1)
    // Write RBG set to test pipeline
    // ...
    // VDMA Frame 0 Addr: 0x0A000000
    // VDMA Frame 1 Addr: 0x0A5EEC00
    // VDMA Frame 2 Addr: 0x0ABDD800
    u32 framesAddr[3] = {0x0A000000, 0x0A5EEC00, 0x0ABDD800};
    // difference : 5E EC00
    u32 diffAddrs = framesAddr[1] - framesAddr[0];
    for (u32 x = 0; x < diffAddrs; x++) {
        Xil_Out32(framesAddr[0] + x, 0x00FFFFFF);
        Xil_Out32(framesAddr[1] + x, 0x00FFFFFF);
        Xil_Out32(framesAddr[2] + x, 0x00FFFFFF);
    }
#endif
    vid.enable();
    vdma_driver.enableRead();
}