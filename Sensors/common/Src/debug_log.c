#include "debug_log.h"
#include "cmsis_os2.h"
#include "usb_task.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "main.h"

extern osMessageQueueId_t usb_tx_queue;

#if DEBUG_LOG_USE_USB_CDC
#include "usbd_cdc_if.h"
#endif

#if DEBUG_LOG_ENABLE

void debug_log_write(const equitrace_type_t level, const char *fmt, ...) {

	char text[DEBUG_LOG_BUFFER_SIZE];

	va_list args;
	va_start(args, fmt);
	int msg_len = vsnprintf(text, sizeof(text), fmt, args);
	va_end(args);

	if(msg_len < 0){
		return;
	}

	if(msg_len >= (int) sizeof(text)){
		msg_len = sizeof(text) - 1;
	}

#if DEBUG_LOG_USE_SWO
// TODO
#elif DEBUG_LOG_USE_SEMIHOST
	buffer[total_len] = '\0';
	printf("%s", buffer);
#elif DEBUG_LOG_USE_USB_CDC
	if (total_len > MAX_BUFFER_SIZE) {
		total_len = MAX_BUFFER_SIZE;
	}

	memcpy(payload.buffer, buffer, total_len);
	payload.len = total_len;

	if (osMessageQueuePut(usb_queue, &payload, 0, osWaitForever) != osOK) {
		// TODO: Think about good error system...
	}
#elif DEBUG_LOG_USE_UART

	if(usb_tx_queue == NULL){
		return;
	}

	static uint8_t log_seq = 0;

	usb_queue_obj_t payload;
	memset(&payload, 0, sizeof(payload));

	uint16_t frame_len = equitrace_pack(
			payload.buffer,
			(uint8_t) level,
			0x00,
			log_seq,
			(const uint8_t *) text,
			(uint8_t) msg_len
	);

	if(frame_len == 0){
		return;
	}

	payload.len = frame_len;

	if(osMessageQueuePut(usb_tx_queue, &payload, 0, 0) != osOK){
		// Queue Full so we'll drop the log
		// TODO: the current queue full handling is shit, definetly have to improve this...
	}

#else
	/* No transport enabled: drop the log. */
#endif
}

#endif // DEBUG_LOG_ENABLE
