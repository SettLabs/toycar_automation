/*
 * cbTools.h
 *
 *  Created on: Oct 7, 2025
 *      Author: Michiel
 */

#ifndef INC_CBTOOLS_H_
#define INC_CBTOOLS_H_

/* Includes ------------------------------------------------------------------*/
#include "circular_buffer.h"
/* Private includes ----------------------------------------------------------*/

/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/


/* Exported functions prototypes ---------------------------------------------*/
cb_rw_result_t cb_write_HexByteArrayNoPrefix( circular_buffer_t *cb, const uint8_t *data, uint8_t length );
cb_rw_result_t cb_write_byte_as_hex_noprefix( circular_buffer_t *cb, uint8_t hex );
cb_rw_result_t cb_write_byte_as_hex( circular_buffer_t *cb, uint8_t value );
cb_rw_result_t cb_write_word_as_hex( circular_buffer_t *cb, uint16_t value);
cb_rw_result_t cb_write_dword_as_hex( circular_buffer_t *cb, uint32_t value);
cb_rw_result_t cb_write_as_dec(circular_buffer_t *cb, uint32_t value);
cb_rw_result_t cb_transfer_to_cb(circular_buffer_t *cb1, circular_buffer_t *cb2, const uint16_t count);
#endif /* INC_CBTOOLS_H_ */
