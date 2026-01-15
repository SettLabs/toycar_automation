/* Includes ------------------------------------------------------------------*/
#include "../Inc/hardware.h"

#include "stm32u0xx_ll_bus.h"
#include "stm32u0xx_ll_exti.h"
#include "stm32u0xx_ll_gpio.h"


/* Shared variables ----------------------------------------------------------*/

void LL_Configure_GPIO(void) {
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);

    /* Outputs */
    // Make the LED outputs -> A14
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_15, LL_GPIO_MODE_OUTPUT);

    // Motor driver pins
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_4, LL_GPIO_MODE_OUTPUT); //AIN2
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_5, LL_GPIO_MODE_OUTPUT); //AIN1
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_6, LL_GPIO_MODE_OUTPUT); //BIN1
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_7, LL_GPIO_MODE_OUTPUT); //BIN2

    /* Inputs */
    // Sensor 3
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_3, LL_GPIO_MODE_INPUT);
    LL_EXTI_SetEXTISource(LL_EXTI_CONFIG_PORTB, LL_EXTI_CONFIG_LINE3);
    LL_EXTI_EnableFallingTrig_0_31(LL_EXTI_LINE_3);
    LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_3);              // Unmask EXTI3 interrupt!

    // Sensor 4
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_4, LL_GPIO_MODE_INPUT);
    LL_EXTI_SetEXTISource(LL_EXTI_CONFIG_PORTB, LL_EXTI_CONFIG_LINE4);
    LL_EXTI_EnableFallingTrig_0_31(LL_EXTI_LINE_4);
    LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_4);              // Unmask EXTI3 interrupt!

    // Sensor 5
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_5, LL_GPIO_MODE_INPUT);
    LL_EXTI_SetEXTISource(LL_EXTI_CONFIG_PORTB, LL_EXTI_CONFIG_LINE5);
    LL_EXTI_EnableFallingTrig_0_31(LL_EXTI_LINE_5);
    LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_5);              // Unmask EXTI3 interrupt!

    // Sensor 6
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_6, LL_GPIO_MODE_INPUT);
    LL_EXTI_SetEXTISource(LL_EXTI_CONFIG_PORTB, LL_EXTI_CONFIG_LINE6);
    LL_EXTI_EnableFallingTrig_0_31(LL_EXTI_LINE_6);
    LL_EXTI_EnableIT_0_31(LL_EXTI_LINE_6);              // Unmask EXTI3 interrupt!

    NVIC_EnableIRQ(EXTI2_3_IRQn);
    NVIC_SetPriority(EXTI2_3_IRQn, 3);

    NVIC_EnableIRQ(EXTI4_15_IRQn);
    NVIC_SetPriority(EXTI4_15_IRQn, 5);
}
void LL_Configure_PWM(void) {
    // Set alternate mode
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_8, LL_GPIO_MODE_ALTERNATE); //PWMB
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_9, LL_GPIO_MODE_ALTERNATE); //PWMA

    /* (2) AF1 for TIM1_CH signals */
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_8,LL_GPIO_AF_1); //TM1_CH1
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_9,LL_GPIO_AF_1); //TM1_CH2
}
void Configure_USART_GPIO(void) {
    /* USART2 PA2=TX , PA3 = RX */

    /* Enable the peripheral clock of GPIOA */
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);

    /* GPIO configuration for USART4 signals */
    /* (1) Select Alternate Function (AF) mode (b10) */
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_2, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_3, LL_GPIO_MODE_ALTERNATE);

    /* (2) AF7 for USART2 signals */
    LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_2,LL_GPIO_AF_7);
    LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_3,LL_GPIO_AF_7);

    LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_3, LL_GPIO_PULL_UP); // RX Pin

    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_2, LL_GPIO_SPEED_FREQ_HIGH);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_3, LL_GPIO_SPEED_FREQ_HIGH);
}