/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32u0xx.h"
#include "stm32u083xx.h"
#include "cb_tools.h"
#include "circular_buffer.h"

/* Private includes ----------------------------------------------------------*/

/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/
  // Helper macros for common set/clear pattern
#define COND_SET_BIT(reg, bit, condition) do { \
if (condition) reg.bits.bit = 1; \
} while(0)

#define COND_CLEAR_BIT(reg, bit, condition) do { \
if (condition) reg.bits.bit = 0; \
} while(0)

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);
void Init(void);
void I2C_Simple_Commands( uint8_t cmd);
void I2C_Process_Command( );
void State_Update();
void findCommand(circular_buffer_t *cb, circular_buffer_t *buffer, uint8_t eol);
void processCommand(circular_buffer_t *buffer);
void process_exti_events(void);
/* Private defines -----------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H */
