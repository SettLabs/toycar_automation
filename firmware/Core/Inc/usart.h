#ifndef INC_USART__H_
#define INC_USART__H_
#include "stm32u083xx.h"


#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "circular_buffer.h"

/* Private includes ----------------------------------------------------------*/
/* Shared Variables  ---------------------------------------------------------*/
extern __IO uint32_t tickCount;
extern __IO uint16_t error;

/* Exported constants --------------------------------------------------------*/

/* Exported enums  ------------------------------------------------------------*/
typedef enum {
    USART_PORT1=0,
    USART_PORT2,
    USART_PORT3,
    USART_PORT4,
	USART_PORT_COUNT
} usart_id_t;

// Peripheral array
static USART_TypeDef *const usart_ports[USART_PORT_COUNT] = {
    USART1,
    USART2,
    USART3,
    USART4
};

// Clock enable masks for APB1/APB2
static const uint32_t usart_clk_masks[USART_PORT_COUNT] = {
    RCC_APBENR2_USART1EN,  // USART1
    RCC_APBENR1_USART2EN,  // USART2
    RCC_APBENR1_USART3EN,  // USART3
    RCC_APBENR1_USART4EN
};
static volatile uint32_t  *const usart_clk_apb[USART_PORT_COUNT] = {
	&RCC->APBENR2, // USART1
	&RCC->APBENR1, // USART2
	&RCC->APBENR1, // USART3
    &RCC->APBENR1  // USART4
};
// NVIC IRQs
static const IRQn_Type usart_irqs[USART_PORT_COUNT] = {
    USART1_IRQn,			 // USART1
    USART2_LPUART2_IRQn,	 // USART2
    USART3_LPUART1_IRQn,	 // USART3
    USART4_LPUART3_IRQn		 // USART4
};
/* Exported functions prototypes ---------------------------------------------*/
void UART_Configure(void);
void UART_Configure_GPIO(void);

void UART_init( usart_id_t port, uint32_t baud, bool_t swap, circular_buffer_t *cb );
void UART_send_CB( usart_id_t port, circular_buffer_t *cb);

/* Private defines -----------------------------------------------------------*/
#define ERROR_UART_TRANSMIT 0x20
#define ERROR_UART_ISR_TC 	0x21
#define ERROR_UART_TIMEOUT  0x22

extern uint32_t Tock;
#ifdef __cplusplus
}
#endif

#endif /* INC_USART__H_ */
