/**
  ******************************************************************************
  * @file           : cbTools.c
  * @brief          : Various utility functions for working with Circular Buffers
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "cb_tools.h"
/* Private includes ----------------------------------------------------------*/

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/

/* Private macro -------------------------------------------------------------*/

/* Shared Variables  ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private user code ---------------------------------------------------------*/


/**
 * Write an array of bytes as hexadecimal characters (no prefix) to a circular buffer.
 * Each byte is converted to two ASCII hex characters (high nibble first, then low nibble).
 *
 * The write stops if the circular buffer becomes full or invalid.
 *
 * Returns a cb_rw_result_t struct:
 *   - status: CB_IS_OK if all bytes were successfully written
 *             CB_IS_NULL if the buffer is invalid
 *             CB_IS_FULL if the buffer became full before all bytes were written
 *   - rws: number of characters actually written to the buffer (2 per byte written, may be partial)
 *
 * Usage:
 *   cb_rw_result_t res = cb_write_HexByteArrayNoPrefix(&myBuffer, data, length);
 *   if (res.status == CB_IS_OK) {
 *       // All bytes written successfully
 *   } else if (res.status == CB_IS_FULL) {
 *       // Partial write, res.rws characters written
 *   } else if (res.status == CB_IS_NULL) {
 *       // Invalid buffer
 *   }
 */
cb_rw_result_t cb_write_HexByteArrayNoPrefix( circular_buffer_t *cb, const uint8_t *data, const uint8_t length ){
	cb_rw_result_t result = { CB_IS_OK, 0 };

	for (uint16_t i = 0; i < length && result.status == CB_IS_OK; i++) {
		const uint8_t byte = data[i];

		const cb_rw_result_t res = cb_write_byte_as_hex(cb,byte);
		result.rws += res.rws;	// Add the amount of actually written bytes (0-2)
		result.status = res.status; // Copy the status
    }
	return result;
}
/**
 * Write a single byte as two hexadecimal ASCII characters (high nibble first, low nibble second)
 * to the provided circular buffer.
 *
 * The write stops if the circular buffer is full or invalid.
 *
 * Returns a cb_rw_result_t struct:
 *   - status: CB_IS_OK if both hex characters were successfully written
 *             CB_IS_NULL if the buffer is invalid
 *             CB_IS_FULL if the buffer became full before both characters were written
 *   - rws: number of characters actually written to the buffer (0, 1, or 2)
 *
 * Usage:
 *   cb_rw_result_t res = cb_write_byte_as_hex(&myBuffer, byte);
 *   if (res.status == CB_IS_OK) {
 *       // Both characters written successfully
 *   } else if (res.status == CB_IS_FULL) {
 *       // Partial write, res.rws characters written
 *   } else if (res.status == CB_IS_NULL) {
 *       // Invalid buffer
 *   }
 */
cb_rw_result_t cb_write_byte_as_hex_noprefix( circular_buffer_t *cb, const uint8_t hex ){
	uint8_t ascii[2] = {hex >> 4, hex & 0x0F};
	ascii[0] += (ascii[0] > 9) ? ('A' - 10) : '0';
	ascii[1] += (ascii[1] > 9) ? ('A' - 10) : '0';
	return cb_write_partial_array_safe(cb,ascii,2);
}
/**
 * Write a word or double-word as hex to a circular buffer.
 * The write stops if the circular buffer is full or invalid.
 * Example: 0x1A3F -> "0x1A3F"
 *
 * Parameters:
 *  - cb: pointer to the circular buffer
 *  - value: the integer value to write
 *  - nibbles: number of nibbles in the value (4 for uint16_t, 8 for uint32_t)
 *
 * Returns:
 *  - cb_rw_result_t with the number of bytes written and status
 */
cb_rw_result_t cb_write_as_hex_n(circular_buffer_t *cb, const uint32_t value, const uint8_t nibbles){
	cb_rw_result_t result = {CB_IS_OK, 0};

	// write '0' and 'x'
	result.status = cb_write_uint8_safe(cb, '0');
	if(result.status != CB_IS_OK) { return result; }
	result.rws++;	// Keep track of tha amount of bytes written so far

	result.status = cb_write_uint8_safe(cb, 'x');
	if(result.status != CB_IS_OK) { return result; }
	result.rws++;

	// write each nibble
	for(uint8_t i = 0; i < nibbles; i++){
		const uint8_t shift = (nibbles - 1 - i) * 4;
		const uint8_t nib = (value >> shift) & 0x0F;
		const uint8_t ascii = (nib > 9) ? ('A' - 10 + nib) : ('0' + nib);

		result.status = cb_write_uint8_safe(cb, ascii);
		if(result.status != CB_IS_OK){
			return result;
		}
		result.rws++;
	}

	return result;
}
/* Convenience wrappers */
cb_rw_result_t cb_write_byte_as_hex(circular_buffer_t *cb, const uint8_t value){
	return cb_write_as_hex_n(cb, value, 2); // 8-bit = 2 nibbles
}
cb_rw_result_t cb_write_word_as_hex(circular_buffer_t *cb, const uint16_t value){
	return cb_write_as_hex_n(cb, value, 4); // 16-bit = 4 nibbles
}
cb_rw_result_t cb_write_dword_as_hex(circular_buffer_t *cb, const uint32_t value){
	return cb_write_as_hex_n(cb, value, 8); // 32-bit = 8 nibbles
}

/**
 * Writes an unsigned 32-bit integer to a circular buffer as an ASCII decimal string.
 *
 * Converts the provided value into its decimal representation (e.g., 1234 -> '1','2','3','4')
 * and writes the result into the buffer using cb_write_PartialArray_safe().
 *
 * Special cases:
 *   - If value == 0, writes a single '0'.
 *
 * Returns:
 *   A cb_rw_result_t structure:
 *     - status: CB_IS_OK if all digits were written successfully.
 *     - rws: the number of bytes actually written to the buffer.
 *
 * Example:
 *     cb_write_as_dec(&cb, 1234);
 *     // writes '1','2','3','4' into cb
 */
cb_rw_result_t cb_write_as_dec(circular_buffer_t *cb, const uint32_t value){
	uint8_t data[9];
	uint32_t tmp=value;

	// handle zero explicitly
	if (tmp == 0) {
		uint8_t zero = '0';
		return cb_write_partial_array_safe(cb, &zero, 1);
	}
	uint8_t digits=0;
	// extract digits in reverse order
	while (tmp > 0 && digits < sizeof(data)) {
		data[digits] = '0' + (tmp % 10);
		tmp /= 10;
		digits++;
	}
	// reverse digits in place
	for (uint8_t i = 0; i < digits / 2; i++) {
		const uint8_t swap = data[i];
		data[i] = data[digits - 1 - i];
		data[digits - 1 - i] = swap;
	}

	return cb_write_partial_array_safe(cb,data,digits);
}

cb_rw_result_t cb_write_Tick(circular_buffer_t *cb, const uint32_t Tick){

	cb_rw_result_t result = {CB_IS_OK, 0};

	result = cb_write_uint8_safe_chain(cb, '[',result);
	if(result.status != CB_IS_OK) { return result; }

	if(Tick>5000){
		const uint16_t ms = Tick%1000;
		uint16_t s = Tick/1000;
		const uint16_t min = s/60;

		// Minutes
		if( min > 0){
			result = cb_write_as_dec(cb,min);
			result = cb_write_uint8_safe_chain(cb, 'm',result);
			if(result.status != CB_IS_OK) { return result; }
			s %= 60;
		}
		// Seconds
		result = cb_write_as_dec(cb,s);
		result = cb_write_uint8_safe_chain(cb, 's',result);
		if(result.status != CB_IS_OK) { return result; }

		result = cb_write_as_dec(cb,ms);
		if(result.status != CB_IS_OK) { return result; }
	}else{
		return cb_write_as_dec(cb,Tick);;
	}
	return cb_write_null_ended_array_safe(cb,(const uint8_t *)"ms] ");
}

cb_rw_result_t cb_transfer_to_cb(circular_buffer_t *cb1, circular_buffer_t *cb2, const uint16_t count) {
	cb_rw_result_t result = { CB_IS_NULL,0 };

	const cb_status_t stat1 = cb_check_status(cb1);
	if ( stat1 == CB_IS_EMPTY || stat1 == CB_IS_NULL  ) {
		result.status=stat1;
		return result;
	}
	const cb_status_t stat2 = cb_check_status(cb2);
	if ( stat2 == CB_IS_NULL || stat2 == CB_IS_FULL  ) {
		result.status=stat2;
		return result;
	}

	for ( uint16_t i=0;i<count;i++) {
		const cb_read_result_t rr = cb_read_uint8(cb1);
		if ( rr.status==CB_IS_OK ) {
			cb_write_uint8_safe(cb2, rr.value);
			result.rws++;
		}
		if ( cb_is_empty(cb1) == TRUE  ) {
			result.status=CB_IS_EMPTY;
			return result;
		}
		if ( cb_is_full(cb2) == TRUE  ) {
			result.status=CB_IS_FULL;
			return result;
		}
	}
	result.status = CB_IS_OK;
	return result;
}
