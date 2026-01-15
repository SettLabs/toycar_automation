/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include "usart.h"

#include "stm32u083xx.h"
#include "circular_buffer.h"
#include "stm32u0xx_ll_usart.h"

/* Shared variables ----------------------------------------------------------*/
circular_buffer_t *uart_rx_buffers[USART_PORT_COUNT];

/* Private variables ---------------------------------------------------------*/
/**
 * Initialise the registers related to the usart provided and enables interrupts
 * Baud is the requested baudrate, defaults to 8 databits, 1 stopbit and no parity
 * Swap refers to swapping tx and rx pin function
 */
void UART_init( usart_id_t port, const uint32_t baud, const bool_t swap, circular_buffer_t *cb ){
	USART_TypeDef *usart = usart_ports[port];
	uart_rx_buffers[port]=cb;	// Store the circular buffer for receiving data

	/* Enable the peripheral clock */
	SET_BIT( *usart_clk_apb[port], usart_clk_masks[port]);

	/* Configure USART */
	LL_USART_SetBaudRate(usart, SystemCoreClock, LL_USART_PRESCALER_DIV1, LL_USART_OVERSAMPLING_16, baud);
	LL_USART_ConfigCharacter(usart, LL_USART_DATAWIDTH_8B, LL_USART_STOPBITS_1, LL_USART_PARITY_NONE);
	LL_USART_SetTransferDirection(usart, LL_USART_DIRECTION_TX_RX); // Enable TX and RX

	if(swap) {
		/* Swap RX and TX this needs to be set before CR1_UE is set */
		LL_USART_SetTXRXSwap(usart, LL_USART_TXRX_SWAPPED);
	}

	/* polling idle frame Transmission */
	uint32_t tickstart = 0;//tickCount;
	while((usart->ISR & USART_ISR_TC) != USART_ISR_TC){
		if ((tickCount - tickstart ) > 5 ){
			error = ERROR_UART_TIMEOUT;
			return;
		}
	}
	/* Clear any power-on glitches/errors before enabling interrupts */
	LL_USART_ClearFlag_ORE(usart);
	LL_USART_ClearFlag_FE(usart);
	LL_USART_ClearFlag_NE(usart);
	LL_USART_ClearFlag_IDLE(usart);

	LL_USART_ClearFlag_TC(usart);			  /* Clear TC flag  (no bit for receive) */
	LL_USART_EnableIT_RXNE(usart);  /* Enable receive interrupt */

	/* Enable USART */
	LL_USART_Enable(usart);	  /* USART_CR1_UE = USART Enable  */

	/* Configure Interrupt & priority */
	NVIC_SetPriority( usart_irqs[port], 1 );
	NVIC_EnableIRQ( usart_irqs[port] );
}
/* *************************************************************************************** */
/**
 * Sends the element at the readIndex of the circular buffer cb over the requested usart
 * - First checks if there's data to send, just returns if not
 * - Checks if the usart TX buffer is free
 */
void UART_send_CB( const usart_id_t port, circular_buffer_t *cb ){
	if((cb_check_status(cb)) == CB_IS_EMPTY )
		return;

	USART_TypeDef *usart = usart_ports[port];

	// Check if the buffer isn't free
	if( !(usart->ISR & USART_ISR_TXE_TXFNF) )
		return;

	const cb_read_result_t res = cb_read_uint8(cb);
	if (res.status==CB_IS_OK) {
		//usart->TDR = res.value;
		LL_USART_TransmitData8(usart, res.value);
	} else if( res.value == CB_IS_NULL ){
		// Init should have been done at start
	}
}

void USART_CommonIRQ( const usart_id_t port ) {
	USART_TypeDef *usart = usart_ports[port];

	/* Check for errors and the Idle line flag */
	if (LL_USART_IsActiveFlag_ORE(usart) ||
		LL_USART_IsActiveFlag_FE(usart)  ||
		LL_USART_IsActiveFlag_NE(usart)  ||
		LL_USART_IsActiveFlag_IDLE(usart))
	{
		/* Clear the flags to unblock the peripheral */
		LL_USART_ClearFlag_ORE(usart);
		LL_USART_ClearFlag_FE(usart);
		LL_USART_ClearFlag_NE(usart);
		LL_USART_ClearFlag_IDLE(usart);
	}

	if (LL_USART_IsActiveFlag_IDLE(usart)) {
		LL_USART_ClearFlag_IDLE(usart);
	}

	if(LL_USART_IsActiveFlag_RXNE_RXFNE(usart) && LL_USART_IsEnabledIT_RXNE(usart)) {
		const uint8_t rec = LL_USART_ReceiveData8(usart); // Use LL macro for 8-bit read
		cb_write_uint8_safe(uart_rx_buffers[port],rec);
	}
}
void USART1_IRQHandler(void){ USART_CommonIRQ(USART_PORT1);}
void USART2_LPUART2_IRQHandler(void){USART_CommonIRQ(USART_PORT2);}
void USART3_LPUART1_IRQHandler(void){USART_CommonIRQ(USART_PORT3);}
void USART4_LPUART3_IRQHandler(void){USART_CommonIRQ(USART_PORT4);}
