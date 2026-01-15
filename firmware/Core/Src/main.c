/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

#include <stdlib.h>
#include <string.h>

#include "../Inc/motor_driver.h"
#include "../Inc/hardware.h"
#include "stm32u083xx.h"
#include "stm32u0xx_ll_tim.h"
#include "usart.h"

/* Private includes ----------------------------------------------------------*/

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/

/* Private macro -------------------------------------------------------------*/

/* Shared Variables  ---------------------------------------------------------*/
extern volatile uint32_t tickCount;
volatile uint32_t tickCount=0;
extern volatile uint16_t error;
volatile uint16_t error = 0;

/* Private variables ---------------------------------------------------------*/
uint16_t heartBeats=0;
uint16_t counter=0;

// Command interface
uint8_t usart2_Input[256];
circular_buffer_t icb_USART2 = CIRCULAR_BUFFER_INIT(usart2_Input);
uint8_t usart2_Output[256];
circular_buffer_t ocb_USART2 = CIRCULAR_BUFFER_INIT(usart2_Output);
uint8_t usart2_cmd[32];
circular_buffer_t cmd_USART2 = CIRCULAR_BUFFER_INIT(usart2_cmd);

volatile uint32_t exti_pending_r_flags = 0;
volatile uint32_t exti_pending_f_flags = 0;
static uint32_t exti4plus_processing_count = 0;
static uint32_t exti2_3_processing_count = 0;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);

/* Private user code ---------------------------------------------------------*/


/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void){

	/* Configure the system clock */
	SystemClock_Config();
	Init();
	HEART_ON;
	cb_write_null_ended_array_safe(&ocb_USART2, (const uint8_t *)"Hello World?\r");

	Motor_Left_Drive(0);
	Motor_Right_Drive(0);

	while (1){
		UART_send_CB(USART_PORT2,&ocb_USART2);	// Move from outgoing buffer to usart
		process_exti_events();
		findCommand(&icb_USART2,&cmd_USART2,'\r');
	}
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
__INLINE void SystemClock_Config(void) {
	/* 1) Enable PWR clock, allows altering PWR->>CR */
	SET_BIT( RCC->APBENR1, RCC_APBENR1_PWREN);

	/* 2) Set voltage scaling to Range 1 /
	/
	* +----------+----------------------+--------------------------+
	* | VOS bits | Voltage range (V) | Typical use |
	* +----------+----------------------+--------------------------+
	* | 00 | 1.2 – 1.4 | Range 0 – Max performance|
	* | 01 | 1.65 – 1.95 | Range 1 – Default |
	* | 10 | 1.5 – 1.8 | Range 2 – Rarely used |
	* | 11 | Reserved | Do not use |
	* +----------+----------------------+--------------------------+
	*/
	// MODIFY_REG(REG, CLEARMASK, SETMASK) WRITE_REG((REG), (((READ_REG(REG)) & (~(CLEARMASK))) | (SETMASK)))
	MODIFY_REG( PWR->CR1, // Register
				PWR_CR1_VOS, // Clear mask
				1 << PWR_CR1_VOS_Pos // Set Mask 0b01
	);

	/* 3) Enable HSI16 oscillator */
	SET_BIT( RCC->CR, RCC_CR_HSION); // enable HSI16
	while (!(RCC->CR & RCC_CR_HSIRDY)) {}

	/* 4) Set AHB prescaler to /2 (SYSCLK = 16MHz / 2 = 8MHz) /
	/
	* +-----------+----------------+------------------+
	* | HPRE bits | SYSCLK division| Resulting SYSCLK |
	* +-----------+----------------+------------------+
	* | 0xxx | /1 | 16 MHz (default) |
	* | 1000 | /2 | 8 MHz |
	* | 1001 | /4 | 4 MHz |
	* | 1010 | /8 | 2 MHz |
	* | 1011 | /16 | 1 MHz |
	* | 1100 | /64 | 250 kHz |
	* | 1101 | /128 | 125 kHz |
	* | 1110 | /256 | 62.5 kHz |
	* | 1111 | /512 | 31.25 kHz |
	* +-----------+----------------+------------------+
	*/
	MODIFY_REG( RCC->CFGR, RCC_CFGR_HPRE, 0 << RCC_CFGR_HPRE_Pos ); // 8= 0b1000
	// Don't forget to update step 6 accordingly!

	/* 5) Select HSI16 as system clock source /
	/
	* +---------+-----------+-----------------+
	* | SW bits | Clk Src | Macro |
	* +---------+-----------+-----------------+
	* | 000 | MSI | RCC_CFGR_SW_MSI |
	* | 001 | HSI16 | RCC_CFGR_SW_HSI |
	* | 010 | HSE | RCC_CFGR_SW_HSE |
	* | 011 | PLLRCLK | RCC_CFGR_SW_PLL |
	* | 100 | LSI | |
	* | 101 | LSE | |
	* | Others | Reserved | |
	* +---------+-----------+-----------------+
	*/
	MODIFY_REG( RCC->CFGR, RCC_CFGR_SW, 1 << RCC_CFGR_SW_Pos ); //1 = 0b001
	while ((RCC->CFGR & RCC_CFGR_SWS) != (1 << RCC_CFGR_SWS_Pos)) {}// SWS! not SW


	/* 6) Update SystemCoreClock global variable */
	SystemCoreClock = 16000000;

	/* 7) Configure 1 ms SysTick */
	SysTick->LOAD = (SystemCoreClock / 1000) - 1; // 1ms tick
	SysTick->VAL = 0;
	SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
	SysTick_CTRL_TICKINT_Msk |
	SysTick_CTRL_ENABLE_Msk;
}
void Init(void) {
	// GPIO
	LL_Configure_GPIO();
	LL_Configure_PWM();
	Configure_USART_GPIO();
	PWM_Init();
	UART_init( USART_PORT2,38400,FALSE, &icb_USART2);	// To outside board
}

void findCommand(circular_buffer_t *cb, circular_buffer_t *buffer, const uint8_t eol) {
	cb_read_result_t res;
	while ((res = cb_read_uint8(cb)).status == CB_IS_OK) {
		const uint8_t byte = res.value; // or res.value depending on your struct
		if (byte == eol) {
			cb_write_uint8_overwrite(buffer,0);
			processCommand(buffer);
		} else {
			cb_write_uint8_overwrite(buffer,byte);
		}
	}
}
void processCommand(circular_buffer_t *buffer) {
	char *cmd = (char*)buffer->buffer;
	char *endPtr;

	if (buffer->writeIndex < 2) {
		buffer->writeIndex=0;
		return;
	}
	long speed = strtol(&cmd[1], &endPtr, 10);
	speed = labs(speed); // Make sure we know the sign

	// Basic validation: ensure we actually read a number
	if (cmd + 1 == endPtr) {
		buffer->writeIndex=0;
		return;
	}
	switch (cmd[0]) {
		case 'F':case 'f': Motor_Both_Drive(speed); break;
		case 'B':case 'b': Motor_Both_Drive(-speed); break;
		case 'L':case 'l':
			// 2. 'next' now points to the 'R'
			if (*endPtr == 'R' || *endPtr == 'r') {
				// Find the second number (starts after 'R')
				const long rightSpeed = strtol(endPtr + 1, NULL, 10);

				// Now apply both to the PWM channels
				Motor_Left_Drive(speed);
				Motor_Right_Drive(rightSpeed);
			}
		default:break;
	}
	// Clear for next command
	buffer->writeIndex=0;
}

// Interrupt handler
void EXTI2_3_IRQHandler(void) {
	exti2_3_processing_count++;

	const uint32_t pending_r = EXTI->RPR1;
	const uint32_t pending_f = EXTI->FPR1;
	if (!(pending_r | pending_f)) return;           // Spurious interrupt


	EXTI->FPR1 = pending_f; // clear *all* flags that fired
	EXTI->RPR1 = pending_r; // clear *all* flags that fired
}
void EXTI4_15_IRQHandler(void) {
	// Atomically snapshot and clear
	const uint32_t pending_r = EXTI->RPR1;
	const uint32_t pending_f = EXTI->FPR1;

	if (!(pending_r | pending_f)) return; // spurious interrupt

	exti4plus_processing_count++;

	EXTI->FPR1 = pending_f; // clear *all* flags that fired
	EXTI->RPR1 = pending_r; // clear *all* flags that fired

	// store for main loop, mask for safety
	exti_pending_r_flags |= pending_r & (
		  EXTI_RPR1_RPIF4  |	// Invalid trans2
		  EXTI_RPR1_RPIF5  |	// Transceiver selection check
		  EXTI_RPR1_RPIF7  |	// Invalid trans1
		  EXTI_RPR1_RPIF15		// Watchdog
	);
	exti_pending_f_flags |= pending_f & (
		  EXTI_FPR1_FPIF4  |	// Invalid trans2
		  EXTI_FPR1_FPIF5  |	// Transceiver selection check
		  EXTI_FPR1_FPIF7  |	// Invalid trans1
		  EXTI_FPR1_FPIF11 |	// 1 Hz
		  EXTI_RPR1_RPIF15		// Watchdog
	);

}
void process_exti_events(void){

	const uint32_t r_flags = exti_pending_r_flags;
	const uint32_t f_flags = exti_pending_f_flags;
	if ( !(r_flags|f_flags) ) return;

	exti4plus_processing_count++;  // Debug visibility

	exti_pending_r_flags = 0;
	exti_pending_f_flags = 0;

}
void SysTick_Handler(void){
	tickCount++;
	heartBeats++;
	if( heartBeats == 1000 ){ // Every 1s second
		HEART_ON;
		heartBeats=0;
	}else if( heartBeats == 50){ // Stay on for 50ms
		HEART_OFF;
	}
}
/******************************************************************************/
/*            Cortex-M0 Plus Processor Exceptions Handlers                    */
/******************************************************************************/
/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
