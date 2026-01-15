//
// Created by Michiel on 15/01/2026.
//

#include "../Inc/motor_driver.h"

#include "hardware.h"
#include "stm32u0xx_ll_bus.h"
#include "stm32u0xx_ll_tim.h"
#include "stm32u0xx_ll_gpio.h"

void PWM_Init(void) {
    // 1. Correct Bus Clock for TIM1
    LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_TIM1);

    // 2. Set Period and Mode
    LL_TIM_SetPrescaler(TIM1, 0);
    LL_TIM_SetAutoReload(TIM1, 1000);

    // IMPORTANT: Set PWM Mode
    LL_TIM_OC_SetMode(TIM1, LL_TIM_CHANNEL_CH1, LL_TIM_OCMODE_PWM1);
    LL_TIM_OC_SetMode(TIM1, LL_TIM_CHANNEL_CH2, LL_TIM_OCMODE_PWM1);

    // 3. Set the Duty Cycle (Pulse)
    LL_TIM_OC_SetCompareCH1(TIM1, 500); // 50%
    LL_TIM_OC_SetCompareCH2(TIM1, 500); // 50%

    // 4. Connect and Enable
    LL_TIM_CC_EnableChannel(TIM1, LL_TIM_CHANNEL_CH1);
    LL_TIM_CC_EnableChannel(TIM1, LL_TIM_CHANNEL_CH2);
    LL_TIM_EnableAllOutputs(TIM1); // The MOE bit for TIM1

    // 5. Start
    LL_TIM_EnableCounter(TIM1);
}
void Motor_Both_Drive(int32_t speed) {
    Motor_Left_Drive(speed);
    Motor_Right_Drive(speed);
}
void Motor_Left_Drive(int32_t speed) {
    if (speed > 0) { // Forward
        LL_GPIO_ResetOutputPin(A_Port, A1);
        LL_GPIO_SetOutputPin(A_Port, A2);
    } else if (speed < 0) { // Reverse
        LL_GPIO_SetOutputPin(A_Port, A1 );
        LL_GPIO_ResetOutputPin(A_Port, A2);
        speed = -speed; // PWM must be positive
    } else { // Brake
        LL_GPIO_SetOutputPin(A_Port, A1);
        LL_GPIO_SetOutputPin(A_Port, A2);
    }

    if (speed > 999)
        speed = 999;
    LL_TIM_OC_SetCompareCH2(TIM1, (uint32_t)speed);
}
void Motor_Right_Drive(int32_t speed) {
    if (speed > 0) { // Forward
        LL_GPIO_ResetOutputPin(A_Port, B1);
        LL_GPIO_SetOutputPin(A_Port, B2);
    } else if (speed < 0) { // Reverse
         LL_GPIO_SetOutputPin(A_Port, B1 );
        LL_GPIO_ResetOutputPin(A_Port, B2);
        speed = -speed; // PWM must be positive
    } else { // Brake
        LL_GPIO_SetOutputPin(A_Port, B1);
        LL_GPIO_SetOutputPin(A_Port, B2);
    }

    if (speed > 999)
        speed = 999;
    LL_TIM_OC_SetCompareCH1(TIM1, (uint32_t)speed);
}