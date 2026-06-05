#include "debug_log.h"
#include "cmsis_os2.h"
#include "usb_task.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "main.h"

#define DEBUG_DMA_QUEUE_LEN       16
#define DEBUG_DMA_FRAME_SIZE      256
#define DEBUG_LOG_MAX_PAYLOAD     200

extern osMessageQueueId_t usb_tx_queue;
extern UART_HandleTypeDef huart2;

#if DEBUG_LOG_USE_USB_CDC
#include "usbd_cdc_if.h"
#endif

#if DEBUG_LOG_ENABLE

typedef struct {
	uint8_t buffer[DEBUG_DMA_FRAME_SIZE];
	uint16_t len;
} debug_dma_frame_t;

static debug_dma_frame_t dma_queue[DEBUG_DMA_QUEUE_LEN];

static volatile uint8_t dma_head = 0;
static volatile uint8_t dma_tail = 0;
static volatile uint8_t dma_busy = 0;

static volatile uint32_t dma_dropped_logs = 0;
static volatile uint32_t dma_failed_starts = 0;
static volatile uint32_t dma_transmitted_frames = 0;
static volatile uint32_t uart_error_count = 0;
static volatile uint32_t dma_queue_high_water = 0;

static volatile uint8_t log_seq = 0;
/* Runtime suspend flag for normal logging; when non-zero normal logs are dropped. */
volatile int debug_log_suspended = 0;

/*
 * Restore global IRQ enable state to what it was before __disable_irq().
 */
static inline void debug_restore_irq(uint32_t primask)
{
	if (primask == 0U) {
		__enable_irq();
	}
}

/*Must be called with IRQs disabled (otherwise racing conditions)*/
static void debug_uart_dma_kick_locked(void)
{
	if (dma_busy) {
		return;
	}

	while (dma_head != dma_tail) {
		debug_dma_frame_t *frame = &dma_queue[dma_tail];

		dma_busy = 1;

		HAL_StatusTypeDef status = HAL_UART_Transmit_DMA(
				&huart2,
				frame->buffer,
				frame->len
		);

		if (status == HAL_OK) {
			return;
		}

		/*
		 * If DMA start failed, drop this frame and try the next one.
		 * Otherwise the logger could get stuck forever.
		 */
		dma_busy = 0;
		dma_failed_starts++;

		dma_tail = (uint8_t)((dma_tail + 1U) % DEBUG_DMA_QUEUE_LEN);
	}
}
/*
 * Enqueue one fully packed frame.
 *
 * This function copies the frame into persistent memory.
 * This is essential because DMA must not use a stack buffer.
 */
void debug_uart_dma_enqueue(const uint8_t *data, uint16_t len)
{
	if (data == NULL || len == 0U || len > DEBUG_DMA_FRAME_SIZE) {
		return;
	}

	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	uint8_t next_head = (uint8_t)((dma_head + 1U) % DEBUG_DMA_QUEUE_LEN);

	if (next_head == dma_tail) {
		dma_dropped_logs++;
		debug_restore_irq(primask);
		return;
	}

	memcpy(dma_queue[dma_head].buffer, data, len);
	dma_queue[dma_head].len = len;

	dma_head = next_head;

	/* Update high-water mark */
	uint8_t head = dma_head;
	uint8_t tail = dma_tail;
	uint8_t occupancy = (uint8_t)((head + DEBUG_DMA_QUEUE_LEN - tail) % DEBUG_DMA_QUEUE_LEN);
	if ((uint32_t)occupancy > dma_queue_high_water) {
		dma_queue_high_water = occupancy;
	}

	debug_uart_dma_kick_locked();

	debug_restore_irq(primask);
}

/*
 * HAL callback.
 *
 * Called when one UART DMA TX transfer completed.
 * Do not log from inside this callback.
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart == NULL || huart->Instance != USART2) {
		return;
	}

	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	if (dma_busy) {
		dma_tail = (uint8_t)((dma_tail + 1U) % DEBUG_DMA_QUEUE_LEN);
		dma_busy = 0;
		dma_transmitted_frames++;
	}

	debug_uart_dma_kick_locked();

	debug_restore_irq(primask);
}

/*Function to unstuck our logger when an UART Call fails*/
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	if (huart == NULL || huart->Instance != USART2) {
		return;
	}

	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	// Increment UART error counter
	uart_error_count++;

	// Try to stop any active DMA transfer to recover hardware state
	HAL_StatusTypeDef stop_status = HAL_UART_DMAStop(huart);
	(void)stop_status;

	// Drop the currently active frame and recover the logger.
	if (dma_busy) {
		dma_tail = (uint8_t)((dma_tail + 1U) % DEBUG_DMA_QUEUE_LEN);
		dma_busy = 0;
		dma_failed_starts++;
	}

	/* Try to kick next transfer */
	debug_uart_dma_kick_locked();

	debug_restore_irq(primask);
}

void debug_log_write(const equitrace_type_t level, const char *fmt, ...)
{
	// check that we're now in a ISR (otherwise the logger wont work)
	if (__get_IPSR() != 0U) {
		return;
	}

	extern volatile int debug_log_suspended;
	if (debug_log_suspended) {
		return;
	}

	if (fmt == NULL) {
		return;
	}

	char text[DEBUG_LOG_BUFFER_SIZE];

	va_list args;
	va_start(args, fmt);
	int msg_len = vsnprintf(text, sizeof(text), fmt, args);
	va_end(args);

	if (msg_len < 0) {
		return;
	}

	if (msg_len >= (int)sizeof(text)) {
		msg_len = (int)sizeof(text) - 1;
	}

	if (msg_len > DEBUG_LOG_MAX_PAYLOAD) {
		msg_len = DEBUG_LOG_MAX_PAYLOAD;
	}

#if DEBUG_LOG_USE_SWO
/*
 * TODO
 */
#elif DEBUG_LOG_USE_USB_CDC
	// Removed as PCB now features a dedicated USB->UART IC.
#elif DEBUG_LOG_USE_UART_QUEUE

	if (usb_tx_queue == NULL) {
		return;
	}

	usb_queue_obj_t payload;
	memset(&payload, 0, sizeof(payload));

	uint8_t seq;

	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	seq = log_seq++;
	debug_restore_irq(primask);

	uint16_t frame_len = equitrace_pack(
			payload.buffer,
			(uint8_t)level,
			0x00,
			seq,
			(const uint8_t *)text,
			(uint8_t)msg_len
	);

	if (frame_len == 0U) {
		return;
	}

	payload.len = frame_len;

	if (osMessageQueuePut(usb_tx_queue, &payload, 0, 0) != osOK) {
		// queue full drop the log
	}

#elif DEBUG_LOG_USE_UART_DMA

	uint8_t temp_frame[DEBUG_DMA_FRAME_SIZE];
	uint8_t seq;

	// disable the IRQs to vermeiden racing conditions
	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	seq = log_seq++;
	debug_restore_irq(primask);

	uint16_t frame_len = equitrace_pack(
			temp_frame,
			(uint8_t)level,
			0x00,
			seq,
			(const uint8_t *)text,
			(uint8_t)msg_len
	);

	if (frame_len == 0U || frame_len > DEBUG_DMA_FRAME_SIZE) {
		return;
	}

	debug_uart_dma_enqueue(temp_frame, frame_len);

#else
	 // No transport enabled: drop the log.
#endif
}

/* Split a large binary payload into multiple equitrace frames and enqueue them
 * for DMA transmission. Returns 0 on success, -1 on failure. */
int debug_log_send_tband_snapshot(const uint8_t *data, size_t len, uint8_t session_id)
{
	if (data == NULL || len == 0U) {
		return -1;
	}

	size_t remaining = len;
	const uint8_t *ptr = data;
	uint8_t seq = 0;

	while (remaining > 0U) {
		uint8_t chunk = (uint8_t)((remaining > MAX_PAYLOAD_LENGTH) ? MAX_PAYLOAD_LENGTH : remaining);
		uint8_t temp_frame[DEBUG_DMA_FRAME_SIZE];
		uint16_t frame_len = equitrace_pack(
				temp_frame,
				(uint8_t)EQUITRACE_TBAND_CHUNK,
				session_id,
				seq++,
				ptr,
				chunk
		);

		if (frame_len == 0U) {
			return -1;
		}

		debug_uart_dma_enqueue(temp_frame, frame_len);

		ptr += chunk;
		remaining -= chunk;
	}

	return 0;
}

#endif /* DEBUG_LOG_ENABLE */

int debug_log_get_stats(debug_log_stats_t *out)
{
	if (out == NULL) {
		return -1;
	}

	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	out->dma_dropped_logs = dma_dropped_logs;
	out->dma_failed_starts = dma_failed_starts;
	out->dma_transmitted_frames = dma_transmitted_frames;
	out->uart_error_count = uart_error_count;
	out->dma_queue_high_water = dma_queue_high_water;

	debug_restore_irq(primask);

	return 0;
}
