/*
 * types.h
 *
 *  Created on: Oct 5, 2025
 *      Author: Michiel
 */

#ifndef RATEL_CIRCULAR_BUFFER_H_
#define RATEL_CIRCULAR_BUFFER_H_

#include <stdint.h>
#include "types.h"

// NULL
#ifndef NULL
	#define NULL ((void*)0)
#endif

// Circular buffer
typedef struct {
    uint8_t *buffer;
    uint16_t size;
    uint16_t readIndex;
    uint16_t writeIndex;
} circular_buffer_t;

typedef uint8_t cb_status_t;
enum {
	CB_IS_OK      = 0x00,
	CB_IS_NULL    = 0x01,
    CB_IS_EMPTY   = 0x02,
	CB_IS_FULL    = 0x03
};

// Used for returning both status of the operation and the amount of elements written/read.
typedef struct {
	cb_status_t status;
	uint16_t rws;		// The amount of elements read or written
} cb_rw_result_t;

// Used for returning both the status of the operation and the read byte value
typedef struct {
    cb_status_t status;
    uint8_t value; // The byte read
} cb_read_result_t;

#define ELEMENTS(arr) (sizeof(arr)/sizeof((arr)[0]))
#define CIRCULAR_BUFFER_INIT(arr) { .buffer = arr, .writeIndex = 0, .readIndex = 0, .size = (ELEMENTS(arr)) }
#define REGULAR_BUFFER_INIT(arr) { .buffer = arr, .writeIndex = 0, .size = (ELEMENTS(arr)) }

/*
 * Usage: uint8_t bufferArray[64];
		  circular_buffer_t inputCircular= CIRCULAR_BUFFER_INIT(bufferArray);
		  Can't define first and init later!
 */

/* ************************ INLINE FUNCTIONS ********************************************* */
/* ************ STATUS ****************** */
/**
 * Determines the amount of used indexes in the circular buffer
 * @return an uint16_t
 * 		- 0 on both an empty and invalid buffer, use cb_check_status(cb) to verify, NOT cb_is_empty(cb)
 * 		- Other value is the used size
 */
static inline uint16_t cb_used_size(const circular_buffer_t *cb){
	if( cb == NULL || cb->buffer == NULL )
		return 0; // Circular buffer is invalid
	if( cb->readIndex <= cb->writeIndex )
		return cb->writeIndex - cb->readIndex; // readerIndex before writerIndex
	return (cb->size - cb->readIndex + cb->writeIndex)%cb->size; //  writerIndex looped
}
/**
 * Checks if the provided circular buffer is full, does NOT check if Null!
 * @param cb The circular buffer to check
 * @return TRUE if full and FALSE if not
 *
 * Usage: In a loop after the buffer is checked for NULL to minimize needed checks
 */
static inline bool_t cb_is_full(const circular_buffer_t *cb){
	if( (cb->writeIndex+1)%cb->size == cb->readIndex )
		return TRUE;
	return FALSE;
}
/**
 * Checks if the provided circular buffer is empty, does NOT check if Null!
 * @param cb The circular buffer to check
 * @return TRUE if empty and FALSE if not
 *
 * Usage: In a loop after the buffer is checked for NULL to minimize needed checks
 */
static inline bool_t cb_is_empty(const circular_buffer_t *cb){
	if( cb->readIndex==cb->writeIndex )
		return TRUE;
	return FALSE;
}
/**
 * Checks the status of the provided circular_buffer_t:
 * @param cb The circular buffer to check the amount of elements used of
 * @return a cb_status_t enum value:
 *   - CB_IS_NULL if the buffer is invalid
 *   - CB_IS_FULL if the buffer is full
 *   - CB_IS_EMPTY if the buffer is empty
 *   - CB_IS_OK if neither of the earlier states
 *
 * Usage:
 * cb_status_t status = cb_check_status(cb);
 * switch( status ){
 * 		case CB_IS_NULL:  break;
 * 		case CB_IS_EMPTY: break;
 * 		case CB_IS_FULL:  break;
 * 		case CB_IS_OK:    break;
 * 	}
 * 	Or just the if's you need
 */
static inline cb_status_t cb_check_status(const circular_buffer_t *cb){
	if( cb == NULL || cb->buffer == NULL )
		return CB_IS_NULL;
	if( cb->readIndex==cb->writeIndex )
		return CB_IS_EMPTY;
	if ( cb_is_full(cb) == TRUE)
	    return CB_IS_FULL;
	return CB_IS_OK;
}
static inline void cb_reset(circular_buffer_t *cb) {
	cb->readIndex=0;
	cb->writeIndex=0;
}
/* ************ WRITING ****************** */
/**
 * Only write a value to a valid uint8_t circular buffer if it's not full. If written, index is incremented
 * Returns a cb_status_t enum value:
 *   - CB_IS_NULL if the buffer is invalid
 *   - CB_IS_FULL if the buffer is full, so can't write
 *   - CB_IS_OK if data was written
 *
 * Usage:
 * 		 cb_status_t status = cb_write_uint8_safe(&buf, val);
 */
static inline cb_status_t cb_write_uint8_safe(circular_buffer_t *cb, const uint8_t val) {
	const cb_status_t status = cb_check_status(cb);
	if (status == CB_IS_NULL || status == CB_IS_FULL)
		return status;

	cb->buffer[cb->writeIndex] = val;
	cb->writeIndex = (cb->writeIndex + 1) % cb->size;
    return CB_IS_OK;
}
static inline cb_status_t cb_write_uint16_safe(circular_buffer_t *cb, const uint16_t val) {
	const cb_status_t status = cb_check_status(cb);
	if (status == CB_IS_NULL || status == CB_IS_FULL)
		return status;
	if ( cb->size-cb_used_size(cb)<3 ) // Need to be able to add 2 bytes
		return CB_IS_FULL;
	cb->buffer[cb->writeIndex] = (val >> 8) & 0xFF;; // msb first
	cb->writeIndex = (cb->writeIndex + 1) % cb->size;

	cb->buffer[cb->writeIndex] = val & 0xFF; // lsb last
	cb->writeIndex = (cb->writeIndex + 1) % cb->size;

	return CB_IS_OK;
}
static inline cb_rw_result_t cb_write_uint8_safe_chain(circular_buffer_t *cb, const uint8_t val, cb_rw_result_t result) {
	result.status = cb_check_status(cb);
	if (result.status == CB_IS_NULL || result.status == CB_IS_FULL)
		return result;

	cb->buffer[cb->writeIndex] = val;
	cb->writeIndex = (cb->writeIndex + 1) % cb->size;
	result.rws++;
	return result;
}
/**
 * Always write val to a valid uint8_t circular. If circ buffer is full, reader index is incremented first.
 * After writing, writerIndex is incremented
 * Returns a cb_status_t enum value:
 *   -  CB_IS_NULL if the buffer is invalid
 *   -  CB_IS_OK if data was written
 *
 * Usage:
 * 		 cb_status_t status = cb_write_uint8_safe(&buf, val);
 */
static inline cb_status_t cb_write_uint8_overwrite(circular_buffer_t *cb, uint8_t val) {
	const cb_status_t status = cb_check_status(cb);
	if( status == CB_IS_NULL )
		return CB_IS_NULL;

	if (status == CB_IS_FULL )
        cb->readIndex = (cb->readIndex + 1) % cb->size; // make space

	cb->buffer[cb->writeIndex] = val;
	cb->writeIndex = (cb->writeIndex + 1) % cb->size;

    return CB_IS_OK;
}
/**
 * Only copy the data to a valid uint8_t circular buffer if/as long as it's not full. If written, writerIndex is incremented
 * Note: Don't forget to check if it did a partial or full write
 *
 * Returns a cb_rw_result_t struct:
 *   - status: CB_IS_NULL if the buffer is invalid
 *             CB_IS_FULL if no space was available for all data, check rws
 *             CB_IS_OK if all data was written
 *   - rws: number of bytes actually written
 *
 * Usage:
 *
 * 		 cb_rw_result_t result = cb_write_NullEndedArray_safe(&buf, &data);
 */
static inline cb_rw_result_t cb_write_null_ended_array_safe( circular_buffer_t *cb, const uint8_t *data ){
	cb_rw_result_t result = { CB_IS_OK, 0 };

	const cb_status_t status = cb_check_status(cb);
	if (status == CB_IS_NULL || status == CB_IS_FULL){
		result.status = status;
		return result;
	}

    while( *data != 0x00 ){
    	cb->buffer[cb->writeIndex] = *data++;
    	cb->writeIndex = (cb->writeIndex + 1) % cb->size;
    	result.rws ++;
    	if ( cb_is_full( cb ) == TRUE){
    		result.status=CB_IS_FULL;
    		return result;
    	}
    }
    return result;
}
/**
 * Only copy the data to a valid uint8_t circular buffer if/as long as it's not full. If written, writerIndex is incremented
 * Note: Don't forget to check if it did a partial or full write
 *
 * Returns a cb_rw_result_t struct:
 *   - status: CB_IS_NULL if the buffer is invalid
 *             CB_IS_FULL if no space was available for all data, check rws
 *             CB_IS_OK if all data was written
 *   - rws: number of bytes actually written
 *
 * Usage:
 *
 * 		 cb_rw_result_t result = cb_write_PartialArray_safe(&buf, &data, 23);
 */
static inline cb_rw_result_t cb_write_partial_array_safe( circular_buffer_t *cb, const uint8_t *data, const uint16_t count ){
	cb_rw_result_t result = { CB_IS_OK, 0 };

	const cb_status_t status = cb_check_status(cb);
	if (status == CB_IS_NULL || status == CB_IS_FULL){
		result.status = status;
		return result;
	}
    for( uint16_t temp=0; temp<count; temp++ ){
    	cb->buffer[cb->writeIndex] = *data++;
    	cb->writeIndex = (cb->writeIndex + 1) % cb->size;
    	result.rws ++;
    	if ( cb_is_full( cb ) == TRUE){
    		result.status=CB_IS_FULL;
    		return result;
    	}
    }
    return result;
}
/**
 * Undo a number of writes in the circular buffer by decrementing the writeIndex.
 *
 * This function effectively "rolls back" the last `count` write operations,
 * allowing partial writes to be undone. If the writeIndex reaches the start
 * of the buffer, it wraps around to the end.
 *
 * Parameters:
 *   cb    - pointer to the circular_buffer_t to operate on
 *   count - number of writes to undo
 *
 * Returns:
 *   The current status of the circular buffer after undo:
 *     CB_IS_NULL  - if the buffer or its internal array is NULL
 *     CB_IS_EMPTY - if the buffer is now empty
 *     CB_IS_OK    - if buffer is valid and not empty/full
 *
 * Usage:
 *   cb_undo_write(&myBuffer, 3); // Undo last 3 writes
 */
static inline cb_status_t cb_undo_write(circular_buffer_t *cb, const uint16_t count){
	if(!cb || !cb->buffer) return CB_IS_NULL;

	for(uint16_t i = 0; i < count && cb->readIndex!=cb->writeIndex; i++){
		cb->writeIndex = (cb->writeIndex + cb->size - 1) % cb->size; // does the same thing but math
	}
	return cb_check_status(cb);
}

/* ************ READING ****************** */
/**
 * Read value from a uint8_t circular buffer at readIndex but DON'T increment readIndex
 *   - status: CB_IS_NULL if the buffer is invalid
 *             CB_IS_EMPTY if no data is available
 *             CB_IS_OK if data was read
 *   - value: data read if status is CB_IS_OK
 * Usage:
 *  cb_read_result_t res = cb_peek_uint8(&myBuffer);
 *	if (res.status == CB_IS_OK) {
 *		uint8_t byte = res.value;
 *		// use byte
 *	} else {
 *		if( res.status == CB_IS_NULL ){
 *			// init it?
 *		}else if( res.status == CB_IS_EMPTY ){
 *			// jump out of loop?
 *		}
 *	}
 */
static inline cb_read_result_t cb_peek_uint8(const circular_buffer_t *cb) {

	cb_read_result_t result = {CB_IS_OK,0};

	const cb_status_t status = cb_check_status(cb);
	if( status == CB_IS_NULL || status == CB_IS_EMPTY ){
		result.status = status;
		return result;
	}
	// Retrieve the data but don't alter the index
	result.value = cb->buffer[cb->readIndex];
    return result;
}
static inline void cb_use_peek(circular_buffer_t *cb) {
	cb->readIndex = (cb->readIndex + 1) % cb->size;
}
/**
 * Read value from a uint8_t circular buffer at readIndex afterwards increment readIndex
 * Returns a cb_read_result_t struct:
 *   - status: CB_IS_NULL if the buffer is invalid
 *             CB_IS_EMPTY if no data is available
 *             CB_IS_OK if data was read
 *   - value: data read if status is CB_IS_OK
 * Usage:
 *  cb_read_result_t res = cb_read_uint8(&myBuffer);
 *	if (res.status == CB_IS_OK) {
 *		uint8_t byte = res.value;
 *		// use byte
 *	} else {
 *		if( res.status == CB_IS_NULL ){
 *			// init it?
 *		}else if( res.status == CB_IS_EMPTY ){
 *			// jump out of loop?
 *		}
 *	}
 */
static inline cb_read_result_t cb_read_uint8(circular_buffer_t *cb) {
	const cb_read_result_t result = cb_peek_uint8(cb);
	if( result.status==CB_IS_OK)
		cb->readIndex = (cb->readIndex + 1) % cb->size; // increment the index
    return result;
}
/**
 * Read a batch of data from a uint8_t circular buffer starting at readIndex.
 * Each read increments readIndex. The number of bytes read is limited by the
 * smaller of 'count' or the available data in the buffer.
 *
 * Returns a cb_rw_result_t struct:
 *   - status: CB_IS_NULL if the buffer is invalid
 *             CB_IS_EMPTY if no data is available
 *             CB_IS_OK if data was read
 *   - rws: number of bytes actually read
 *
 * Usage:
 *   cb_rw_result_t res = cb_batch_read_uint8(&mycircular, mytarget, n);
 *   if (res.status == CB_IS_OK) {
 *       // Process 'res.rws' bytes in 'mytarget'
 *   }
 */
static inline cb_rw_result_t cb_batch_read_uint8( circular_buffer_t *cb, uint8_t *data, const uint16_t count ){
	cb_rw_result_t result = {CB_IS_OK,0};

	const cb_status_t status = cb_check_status(cb);
	if( status == CB_IS_NULL || status == CB_IS_EMPTY ){
		result.status = status;
		return result;
	}

	uint16_t temp=0;
	for( temp=0; temp < count && cb->readIndex != cb->writeIndex;temp++ ){
		*data++ = cb->buffer[cb->readIndex];
		cb->readIndex = (cb->readIndex + 1) % cb->size;
		result.rws++;
	}
    return result;
}
#endif /* RATEL_CIRCULAR_BUFFER_H_ */
