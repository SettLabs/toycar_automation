//
// Created by Michiel on 09/10/2025.
//

#ifndef RATEL_HARDWARE_H
#define RATEL_HARDWARE_H
/* Includes ------------------------------------------------------------------*/
#include "stm32u0xx.h"
#include "stm32u0xx_ll_gpio.h"

/* Private includes ----------------------------------------------------------*/

/* Exported types ------------------------------------------------------------*/
// MODER MODES
#define INPUT_MODE    0
#define OUTPUT_MODE    1
#define AF_MODE    2

// AF's
#define AF4     4
#define AF5     5
#define AF8     8

//PU/PD
#define PU  1
#define PD  2

#define GPIOA_EXTI 0
#define GPIOB_EXTI 1
#define GPIOC_EXTI 2

//LEDS?
#define HEART_ON  GPIOA->ODR |= GPIO_ODR_OD15        // Heart Beat
#define HEART_OFF GPIOA->ODR &= ~(GPIO_ODR_OD15)

// Motor driver
#define A_Port GPIOA
#define A1 LL_GPIO_PIN_5
#define A2 LL_GPIO_PIN_4
#define B_Port GPIOA
#define B1 LL_GPIO_PIN_6
#define B2 LL_GPIO_PIN_7

#define MPU_INT_ON  GPIOA->ODR |= GPIO_ODR_OD12        // Yellow Led
#define MPU_INT_OFF GPIOA->ODR &= ~(GPIO_ODR_OD12)
#define MPU_INT_TOGGLE GPIOA->ODR ^= GPIO_ODR_OD12     // Toggle bit



/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/


/* Exported functions prototypes ---------------------------------------------*/
void Configure_USART_GPIO(void);
void LL_Configure_PWM(void);
void LL_Configure_GPIO(void);
#endif //RATEL_HARDWARE_H