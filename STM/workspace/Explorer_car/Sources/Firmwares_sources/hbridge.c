#include "hbridge.h"

#define IN1_PIN 11U
#define IN2_PIN 12U

void hbridge_init(void)
{
    /*
     * Enable GPIOA, GPIOB and TIM3 clocks
     */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;


    /*
     * PB11 = H-Bridge IN1
     * PB12 = H-Bridge IN2
     *
     * General purpose push-pull output
     * 2 MHz
     */

    // PB11
    GPIOB->CRH &= ~(0xFU << 12);
    GPIOB->CRH |=  (0x2U << 12);

    // PB12
    GPIOB->CRH &= ~(0xFU << 16);
    GPIOB->CRH |=  (0x2U << 16);


    /*
     * PA6 = TIM3_CH1 PWM
     *
     * Alternate function push-pull
     * 2 MHz
     */
    GPIOA->CRL &= ~(0xFU << 24);
    GPIOA->CRL |=  (0xAU << 24);


    /*
     * TIM3 PWM
     *
     * Timer clock = 8 MHz
     *
     * 8 MHz / 400 = 20 kHz
     */
    TIM3->PSC = 0U;
    TIM3->ARR = 399U;


    /*
     * Channel 1 = output
     */
    TIM3->CCMR1 &= ~TIM_CCMR1_CC1S;


    /*
     * PWM mode 1
     */
    TIM3->CCMR1 &= ~TIM_CCMR1_OC1M;
    TIM3->CCMR1 |= (6U << TIM_CCMR1_OC1M_Pos);


    /*
     * Enable CCR1 preload
     */
    TIM3->CCMR1 |= TIM_CCMR1_OC1PE;


    /*
     * Active-high PWM
     */
    TIM3->CCER &= ~TIM_CCER_CC1P;


    /*
     * Enable channel 1 output
     */
    TIM3->CCER |= TIM_CCER_CC1E;


    /*
     * Enable ARR preload
     */
    TIM3->CR1 |= TIM_CR1_ARPE;


    /*
     * Start with 0% duty
     */
    TIM3->CCR1 = 0U;


    /*
     * Load PSC, ARR and CCR registers
     */
    TIM3->EGR = TIM_EGR_UG;


    /*
     * Start TIM3
     */
    TIM3->CR1 |= TIM_CR1_CEN;


    /*
     * Safe startup
     */
    HBridge_Stop();
}


void HBridge_SetSpeed(uint8_t duty)
{
    if (duty > 100U)
    {
        duty = 100U;
    }

    if (duty == 100U)
    {
        /*
         * CCR > ARR gives continuous HIGH
         */
        TIM3->CCR1 = 400U;
    }
    else
    {
        TIM3->CCR1 =
            ((uint32_t)duty * 400U) / 100U;
    }
}


void HBridge_Stop(void)
{
    /*
     * IN1 = 0
     * IN2 = 0
     * PWM = 0%
     */
    GPIOB->BRR =
        (1U << IN1_PIN) |
        (1U << IN2_PIN);

    HBridge_SetSpeed(0U);
}


void HBridge_Forward(void)
{
    /*
     * IN1 = 1
     * IN2 = 0
     */
    GPIOB->BSRR = (1U << IN1_PIN);
    GPIOB->BRR  = (1U << IN2_PIN);
}


void HBridge_Reverse(void)
{
    /*
     * IN1 = 0
     * IN2 = 1
     */
    GPIOB->BRR  = (1U << IN1_PIN);
    GPIOB->BSRR = (1U << IN2_PIN);
}