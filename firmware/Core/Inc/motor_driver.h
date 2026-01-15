//
// Created by Michiel on 15/01/2026.
//

#ifndef CAR_PWM_H
#define CAR_PWM_H
#include <stdint.h>

void PWM_Init(void);

void Motor_Both_Drive(int32_t speed);
void Motor_Left_Drive(int32_t speed) ;
void Motor_Right_Drive(int32_t speed) ;

#endif //CAR_PWM_H