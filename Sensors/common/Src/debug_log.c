#include "debug_log.h"
#include "cmsis_os2.h"
#include "usb_task.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern osMessageQueueId_t usb_queue;

#if DEBUG_LOG_USE_USB_CDC
#include "usbd_cdc_if.h"
#endif

#if DEBUG_LOG_ENABLE

void debug_log_write(const char *level, const char *fmt, ...) {
    char buffer[DEBUG_LOG_BUFFER_SIZE];
    int prefix_len;
    int msg_len;
    int total_len;

    va_list args;
    va_start(args, fmt);

    prefix_len = snprintf(buffer, sizeof(buffer), "%s;", level);
    if (prefix_len < 0 || prefix_len >= (int)sizeof(buffer)) {
        va_end(args);
        return;
    }

    msg_len = vsnprintf(&buffer[prefix_len], sizeof(buffer) - prefix_len, fmt, args);
    va_end(args);

    if (msg_len < 0) {
        return;
    }

    total_len = prefix_len + msg_len;

    if (total_len >= (int)sizeof(buffer)) {
        total_len = sizeof(buffer) - 1;
    }

    if (total_len + 2 < (int)sizeof(buffer)) {
        buffer[total_len++] = '\r';
        buffer[total_len++] = '\n';
        buffer[total_len] = '\0';
    }

    usb_queue_obj_t payload;
    /* Prefer SWO/ITM output when enabled (works over STLink SWD connection).
       If not enabled, fall back to USB CDC queue as before. */

#if DEBUG_LOG_USE_SWO
#include "core_cm4.h"
    if (total_len > 0) {
        for (int i = 0; i < total_len; ++i) {
            ITM_SendChar((int)buffer[i]);
        }
    }
#elif DEBUG_LOG_USE_SEMIHOST
    /* Use standard IO (printf) which can be captured by the debugger
       when semihosting is enabled in the probe/IDE. This requires no
       additional target pins (works over the SWD debug connection). */
    /* Ensure the buffer is null-terminated for printf */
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
#else
    /* No transport enabled: drop the log. */
#endif
}

#endif // DEBUG_LOG_ENABLE